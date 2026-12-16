/***************************************************************************************************

  Zyan Disassembler Library (Zydis)

  Original Author : Florian Bernd, Joel Hoener

 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.

***************************************************************************************************/

/**
 * @file
 * Provides formatter functions that are shared between the different formatters.
 */

#ifndef ZYDIS_FORMATTER_BASE_H
#define ZYDIS_FORMATTER_BASE_H

#include <Zydis/Formatter.h>
#include <Zydis/Internal/MnemonicData.h>
#include <Zydis/Internal/String.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================================== */
/* Macros                                                                                         */
/* ============================================================================================== */

/* ---------------------------------------------------------------------------------------------- */
/* String                                                                                         */
/* ---------------------------------------------------------------------------------------------- */

/**
 * Appends an unsigned numeric value to the given string.
 *
 * @param   formatter               A pointer to the `ZydisFormatter` instance.
 * @param   base                    The numeric base.
 * @param   str                     The destination string.
 * @param   value                   The value to append.
 * @param   padding_length          The padding length.
 * @param   force_leading_number    Enable this option to prepend a leading `0` if the first
 *                                  character is non-numeric.
 */
#define ZYDIS_STRING_APPEND_NUM_U(formatter, base, str, value, padding_length, \
    force_leading_number) \
    switch (base) \
    { \
    case ZYDIS_NUMERIC_BASE_DEC: \
        ZYAN_CHECK(ZydisStringAppendDecU(str, value, padding_length, \
            (formatter)->number_format[base][0].string, \
            (formatter)->number_format[base][1].string)); \
        break; \
    case ZYDIS_NUMERIC_BASE_HEX: \
        ZYAN_CHECK(ZydisStringAppendHexU(str, value, padding_length, force_leading_number, \
            (formatter)->hex_uppercase, \
            (formatter)->number_format[base][0].string, \
            (formatter)->number_format[base][1].string)); \
        break; \
    default: \
        return ZYAN_STATUS_INVALID_ARGUMENT; \
    }

/**
 * Appends a signed numeric value to the given string.
 *
 * @param   formatter               A pointer to the `ZydisFormatter` instance.
 * @param   base                    The numeric base.
 * @param   str                     The destination string.
 * @param   value                   The value to append.
 * @param   padding_length          The padding length.
 * @param   force_leading_number    Enable this option to prepend a leading `0`, if the first
 *                                  character is non-numeric.
 * @param   force_sign              Enable to print the '+' sign for positive numbers.
 */
#define ZYDIS_STRING_APPEND_NUM_S(formatter, base, str, value, padding_length, \
    force_leading_number, force_sign) \
    switch (base) \
    { \
    case ZYDIS_NUMERIC_BASE_DEC: \
        ZYAN_CHECK(ZydisStringAppendDecS(str, value, padding_length, force_sign, \
            (formatter)->number_format[base][0].string, \
            (formatter)->number_format[base][1].string)); \
        break; \
    case ZYDIS_NUMERIC_BASE_HEX: \
        ZYAN_CHECK(ZydisStringAppendHexS(str, value, padding_length, force_leading_number,  \
            (formatter)->hex_uppercase, force_sign, \
            (formatter)->number_format[base][0].string, \
            (formatter)->number_format[base][1].string)); \
        break; \
    default: \
        return ZYAN_STATUS_INVALID_ARGUMENT; \
    }

/* ---------------------------------------------------------------------------------------------- */
/* Buffer                                                                                         */
/* ---------------------------------------------------------------------------------------------- */

/**
 * Invokes the `ZydisFormatterBufferAppend` routine, if tokenization is enabled for the
 * current pass.
 *
 * @param   buffer  A pointer to the `ZydisFormatterBuffer` struct.
 * @param   type    The token type.
 *
 * Using this macro instead of direct calls to `ZydisFormatterBufferAppend` greatly improves the
 * performance for non-tokenizing passes.
 */
#define ZYDIS_BUFFER_APPEND_TOKEN(buffer, type) \
    if ((buffer)->is_token_list) \
    { \
        ZYAN_CHECK(ZydisFormatterBufferAppend(buffer, type)); \
    }

/**
 * Returns a snapshot of the buffer-state.
 *
 * @param   buffer  A pointer to the `ZydisFormatterBuffer` struct.
 * @param   state   Receives a snapshot of the buffer-state.
 *
 * Using this macro instead of direct calls to `ZydisFormatterBufferRemember` improves the
 * performance for non-tokenizing passes.
 */
#define ZYDIS_BUFFER_REMEMBER(buffer, state) \
    if ((buffer)->is_token_list) \
    { \
        (state) = (ZyanUPointer)(buffer)->string.vector.data; \
    } else \
    { \
        (state) = (ZyanUPointer)(buffer)->string.vector.size; \
    }

/**
 * Appends a string (`STR_`-prefix) or a predefined token-list (`TOK_`-prefix).
 *
 * @param   buffer  A pointer to the `ZydisFormatterBuffer` struct.
 * @param   name    The base name (without prefix) of the string- or token.
 */
#define ZYDIS_BUFFER_APPEND(buffer, name) \
    if ((buffer)->is_token_list) \
    { \
        ZYAN_CHECK(ZydisFormatterBufferAppendPredefined(buffer, TOK_ ## name)); \
    } else \
    { \
        ZYAN_CHECK(ZydisStringAppendShort(&buffer->string, (const ZydisShortString*)&STR_DATA_ ## name)); \
    }

/**
 * Returns a pointer to a predefined string (`STR_DATA_`-prefix) in the given letter-case.
 *
 * @param   name        The base name (without prefix) of the string.
 * @param   letter_case The desired letter-case.
 *
 * Yields the variant `<name>_UPPER` for `ZYDIS_LETTER_CASE_UPPER` and the string itself for each
 * other value. The macro pastes `name` itself instead of handing it to `ZYDIS_SHORTSTRING`, so a
 * name that a header defines as a macro, such as `NEAR`, is not expanded first.
 */
#define ZYDIS_SHORTSTRING_CASE(name, letter_case) \
    (((letter_case) == ZYDIS_LETTER_CASE_UPPER) ? \
        (const ZydisShortString*)&STR_DATA_ ## name ## _UPPER : \
        (const ZydisShortString*)&STR_DATA_ ## name)

/**
 * Appends a string (`STR_`-prefix) or a predefined token-list (`TOK_`-prefix).
 *
 * @param   buffer      A pointer to the `ZydisFormatterBuffer` struct.
 * @param   name        The base name (without prefix) of the string- or token.
 * @param   letter_case The desired letter-case.
 *
 * The string branch pastes `name` itself instead of handing it to `ZYDIS_SHORTSTRING_CASE`, so a
 * name that a header defines as a macro, such as `NEAR`, is not expanded first.
 */
#define ZYDIS_BUFFER_APPEND_CASE(buffer, name, letter_case) \
    if ((buffer)->is_token_list) \
    { \
        ZYAN_CHECK(ZydisFormatterBufferAppendPredefined(buffer, \
            ((letter_case) == ZYDIS_LETTER_CASE_UPPER) ? TOK_ ## name ## _UPPER : TOK_ ## name)); \
    } else \
    { \
        ZYAN_CHECK(ZydisStringAppendShort(&buffer->string, \
            ((letter_case) == ZYDIS_LETTER_CASE_UPPER) ? \
                (const ZydisShortString*)&STR_DATA_ ## name ## _UPPER : \
                (const ZydisShortString*)&STR_DATA_ ## name)); \
    }

/* ---------------------------------------------------------------------------------------------- */

/* ============================================================================================== */
/* Form table                                                                                     */
/* ============================================================================================== */

/**
 * Defines the `ZydisFormatterForm` data-type.
 *
 * An entry of `FORMATTER_FORMS`. Bits 0 and 1 hold the template number of the form, and bit 2
 * holds `default64`. Bits 3 to 6 hold the size decision and the two keyword flags of Intel style,
 * bits 7 to 11 those of AT&T style with its order flag, and bits 12 and 13 the two keyword flags
 * of MASM style.
 */
typedef ZyanU16 ZydisFormatterForm;

/**
 * The mnemonic and the registers of the form imply the size of its memory operand.
 */
#define ZYDIS_FORM_SIZE_IMPLIED 0

/**
 * The text of the form is ambiguous without the size of its memory operand.
 */
#define ZYDIS_FORM_SIZE_NEEDED  1

/**
 * An assembler reads the text of the form without a size at the default operand size of the
 * mode, so the size is needed where a prefix changes the operand size.
 */
#define ZYDIS_FORM_SIZE_DEFAULTED 2

/**
 * Packs the facts of a form into a `ZydisFormatterForm` entry.
 *
 * @param   template_number The number of the name template of the form within its mnemonic.
 * @param   default64       `ZYAN_TRUE`, if the default operand size in 64-bit mode is 64 bits.
 * @param   size_intel      The size decision of Intel and MASM style.
 * @param   osz_intel       The keyword flag of Intel style for a 66H prefix.
 * @param   rexw_intel      The keyword flag of Intel style for REX.W.
 * @param   size_att        The size decision of AT&T style.
 * @param   osz_att         The keyword flag of AT&T style for a 66H prefix.
 * @param   rexw_att        The keyword flag of AT&T style for REX.W.
 * @param   order_att       `ZYAN_TRUE`, if AT&T style prints the operands in the Intel order.
 * @param   osz_masm        The keyword flag of MASM style for a 66H prefix.
 * @param   rexw_masm       The keyword flag of MASM style for REX.W.
 */
#define ZYDIS_FORMATTER_FORM(template_number, default64, size_intel, osz_intel, rexw_intel, \
    size_att, osz_att, rexw_att, order_att, osz_masm, rexw_masm) \
    ((ZydisFormatterForm)((template_number) | ((default64) << 2) | ((size_intel) << 3) | \
        ((osz_intel) << 5) | ((rexw_intel) << 6) | ((size_att) << 7) | ((osz_att) << 9) | \
        ((rexw_att) << 10) | ((order_att) << 11) | ((osz_masm) << 12) | ((rexw_masm) << 13)))

/**
 * Returns the template number of the given `ZydisFormatterForm` entry.
 */
#define ZYDIS_FORMATTER_FORM_TEMPLATE(form) ((form) & 0x03)

/**
 * Returns the `default64` flag of the given `ZydisFormatterForm` entry.
 */
#define ZYDIS_FORMATTER_FORM_DEFAULT64(form) (((form) >> 2) & 0x01)

/**
 * Returns the size decision of Intel style of the given `ZydisFormatterForm` entry.
 */
#define ZYDIS_FORMATTER_FORM_SIZE_INTEL(form) (((form) >> 3) & 0x03)

/**
 * Returns the operand-size flag of Intel style of the given `ZydisFormatterForm` entry.
 */
#define ZYDIS_FORMATTER_FORM_OSZ_INTEL(form) (((form) >> 5) & 0x01)

/**
 * Returns the REX.W flag of Intel style of the given `ZydisFormatterForm` entry.
 */
#define ZYDIS_FORMATTER_FORM_REXW_INTEL(form) (((form) >> 6) & 0x01)

/**
 * Returns the size decision of AT&T style of the given `ZydisFormatterForm` entry.
 */
#define ZYDIS_FORMATTER_FORM_SIZE_ATT(form) (((form) >> 7) & 0x03)

/**
 * Returns the operand-size flag of AT&T style of the given `ZydisFormatterForm` entry.
 */
#define ZYDIS_FORMATTER_FORM_OSZ_ATT(form) (((form) >> 9) & 0x01)

/**
 * Returns the REX.W flag of AT&T style of the given `ZydisFormatterForm` entry.
 */
#define ZYDIS_FORMATTER_FORM_REXW_ATT(form) (((form) >> 10) & 0x01)

/**
 * Returns the operand-order flag of AT&T style of the given `ZydisFormatterForm` entry.
 */
#define ZYDIS_FORMATTER_FORM_ORDER_ATT(form) (((form) >> 11) & 0x01)

/**
 * Returns the operand-size flag of MASM style of the given `ZydisFormatterForm` entry.
 */
#define ZYDIS_FORMATTER_FORM_OSZ_MASM(form) (((form) >> 12) & 0x01)

/**
 * Returns the REX.W flag of MASM style of the given `ZydisFormatterForm` entry.
 */
#define ZYDIS_FORMATTER_FORM_REXW_MASM(form) (((form) >> 13) & 0x01)

/**
 * Returns the keyword flags of the three styles of the given `ZydisFormatterForm` entry.
 *
 * The value is zero for a form that prints no keyword in any style.
 */
#define ZYDIS_FORMATTER_FORM_KEYWORDS(form) ((form) & 0x3660)

/**
 * The form table, with the entry of each instruction form at its form number.
 */
extern const ZydisFormatterForm FORMATTER_FORMS[];

/**
 * The number of entries of `FORMATTER_FORMS`.
 */
extern const ZyanU16 FORMATTER_FORM_COUNT;

/**
 * Defines the `ZydisFormatterKeyword` enum.
 *
 * The keyword that a style prints in front of an instruction for a prefix that changed its
 * operand size and that the rest of its text does not show.
 */
typedef enum ZydisFormatterKeyword_
{
    ZYDIS_FORMATTER_KEYWORD_NONE,
    ZYDIS_FORMATTER_KEYWORD_OSZ16,
    ZYDIS_FORMATTER_KEYWORD_OSZ32,
    ZYDIS_FORMATTER_KEYWORD_REX_W
} ZydisFormatterKeyword;

/**
 * Defines the `ZydisFormatterFormFacts` struct.
 *
 * The facts of the form of an instruction in the style of a formatter.
 */
typedef struct ZydisFormatterFormFacts_
{
    /**
     * The form-table entry of the instruction.
     */
    ZydisFormatterForm form;
    /**
     * The size decision of the style.
     */
    ZyanU8 size;
    /**
     * The keyword that the style prints in front of the instruction.
     */
    ZydisFormatterKeyword keyword;
    /**
     * The operand size of the form without 66H and REX.W in the machine mode of the
     * instruction.
     */
    ZyanU8 default_width;
    /**
     * The operand size that the text of the style spells.
     */
    ZyanU8 width;
} ZydisFormatterFormFacts;

/* ============================================================================================== */
/* Helper functions                                                                               */
/* ============================================================================================== */

/* ---------------------------------------------------------------------------------------------- */
/* Buffer                                                                                         */
/* ---------------------------------------------------------------------------------------------- */

// MSVC does not like the C99 flexible-array extension
#ifdef ZYAN_MSVC
#   pragma warning(push)
#   pragma warning(disable:4200)
#endif

#pragma pack(push, 1)

typedef struct ZydisPredefinedToken_
{
    ZyanU8 size;
    ZyanU8 next;
    ZyanU8 data[];
} ZydisPredefinedToken;

#pragma pack(pop)

#ifdef ZYAN_MSVC
#   pragma warning(pop)
#endif

/**
 * Appends a predefined token-list to the `buffer`.
 *
 * @param   buffer  A pointer to the `ZydisFormatterBuffer` struct.
 * @param   data    A pointer to the `ZydisPredefinedToken` struct.
 *
 * @return  A zycore status code.
 *
 * This function is internally used to improve performance while adding static strings or multiple
 * tokens at once.
 */
ZYAN_INLINE ZyanStatus ZydisFormatterBufferAppendPredefined(ZydisFormatterBuffer* buffer,
    const ZydisPredefinedToken* data)
{
    ZYAN_ASSERT(buffer);
    ZYAN_ASSERT(data);

    // TODO: Merge with last token, if `last->type == predefined->first_token.type`

    const ZyanUSize len = buffer->string.vector.size;
    ZYAN_ASSERT((len > 0) && (len < 256));
    if (buffer->capacity <= len + data->size)
    {
        return ZYAN_STATUS_INSUFFICIENT_BUFFER_SIZE;
    }

    ZydisFormatterToken* const last = (ZydisFormatterToken*)buffer->string.vector.data - 1;
    last->next = (ZyanU8)len;

    ZYAN_MEMCPY((ZyanU8*)buffer->string.vector.data + len, &data->data[0], data->size);

    const ZyanUSize delta = len + data->next;
    buffer->capacity -= delta;
    buffer->string.vector.data = (ZyanU8*)buffer->string.vector.data + delta;
    buffer->string.vector.size = data->size - data->next;
    buffer->string.vector.capacity = ZYAN_MIN(buffer->capacity, 255);

    return ZYAN_STATUS_SUCCESS;
}

/* ---------------------------------------------------------------------------------------------- */
/* General                                                                                        */
/* ---------------------------------------------------------------------------------------------- */

/**
 * Reads the form-table entry of the given instruction.
 *
 * @param   instruction A pointer to the `ZydisDecodedInstruction` struct.
 * @param   form        Receives the entry at the form number of the instruction.
 *
 * @return  `ZYAN_STATUS_SUCCESS`, or `ZYAN_STATUS_INVALID_ARGUMENT` for a form number that the
 *          table holds no entry for.
 */
ZYAN_INLINE ZyanStatus ZydisFormatterHelperGetForm(const ZydisDecodedInstruction* instruction,
    ZydisFormatterForm* form)
{
    ZYAN_ASSERT(instruction);
    ZYAN_ASSERT(form);

    // The caller of a public formatter function fills the instruction, and this is the one place
    // that reads the table.
    if (instruction->form >= FORMATTER_FORM_COUNT)
    {
        return ZYAN_STATUS_INVALID_ARGUMENT;
    }

    *form = FORMATTER_FORMS[instruction->form];
    return ZYAN_STATUS_SUCCESS;
}

/**
 * Reads the facts of the form of the given instruction in the style of the formatter.
 *
 * @param   formatter   A pointer to the `ZydisFormatter` instance.
 * @param   instruction A pointer to the `ZydisDecodedInstruction` struct.
 * @param   facts       Receives the form-table entry, the size decision and the keyword of the
 *                      style, and the default and the printed operand size.
 *
 * @return  The status of `ZydisFormatterHelperGetForm`.
 */
ZyanStatus ZydisFormatterHelperGetFormFacts(const ZydisFormatter* formatter,
    const ZydisDecodedInstruction* instruction, ZydisFormatterFormFacts* facts);

/**
 * Returns the size decision of the given form-table entry in the style of the formatter.
 *
 * @param   formatter   A pointer to the `ZydisFormatter` instance.
 * @param   form        The form-table entry.
 *
 * @return  The `ZYDIS_FORM_SIZE_*` value of the style. The form table holds no size decision for
 *          MASM style, which reads the one of Intel style.
 */
ZYAN_INLINE ZyanU8 ZydisFormatterHelperGetSizeDecision(const ZydisFormatter* formatter,
    ZydisFormatterForm form)
{
    return (formatter->style == ZYDIS_FORMATTER_STYLE_ATT) ?
        ZYDIS_FORMATTER_FORM_SIZE_ATT(form) : ZYDIS_FORMATTER_FORM_SIZE_INTEL(form);
}

/**
 * Picks the name of the given instruction from a record by the slot of its selector.
 *
 * @param   formatter   A pointer to the `ZydisFormatter` instance.
 * @param   context     A pointer to the `ZydisFormatterContext` struct.
 * @param   form        The form-table entry of the instruction.
 * @param   record      The record of the name template of the form.
 *
 * @return  The name.
 */
const ZydisShortString* ZydisFormatterHelperGetRecordMnemonic(const ZydisFormatter* formatter,
    const ZydisFormatterContext* context, ZydisFormatterForm form,
    const ZydisMnemonicRecord* record);

/**
 * Picks the mnemonic of the given instruction in the style of the formatter.
 *
 * @param   formatter   A pointer to the `ZydisFormatter` instance.
 * @param   context     A pointer to the `ZydisFormatterContext` struct.
 * @param   name        Receives the name, or `ZYAN_NULL` for a mnemonic behind the name tables.
 *
 * @return  `ZYAN_STATUS_SUCCESS`, or the status of `ZydisFormatterHelperGetForm` for a mnemonic
 *          whose name depends on its form.
 */
ZYAN_INLINE ZyanStatus ZydisFormatterHelperGetMnemonic(const ZydisFormatter* formatter,
    const ZydisFormatterContext* context, const ZydisShortString** name)
{
    ZYAN_ASSERT(formatter);
    ZYAN_ASSERT(context);
    ZYAN_ASSERT(name);

    const ZydisDecodedInstruction* const instruction = context->instruction;
    if ((ZyanUSize)instruction->mnemonic > ZYDIS_MNEMONIC_MAX_VALUE)
    {
        *name = ZYAN_NULL;
        return ZYAN_STATUS_SUCCESS;
    }

    const ZyanU16* names;
    switch (formatter->style)
    {
    case ZYDIS_FORMATTER_STYLE_ATT:
        names = MNEMONIC_NAMES_ATT;
        break;
    case ZYDIS_FORMATTER_STYLE_INTEL_MASM:
        names = MNEMONIC_NAMES_MASM;
        break;
    default:
        names = MNEMONIC_NAMES_INTEL;
        break;
    }

    ZyanU16 entry = names[instruction->mnemonic];
    if (entry & ZYDIS_MNEMONIC_RECORD_FLAG)
    {
        ZydisFormatterForm form;
        ZYAN_CHECK(ZydisFormatterHelperGetForm(instruction, &form));

        // A mnemonic has one record per name template, in the order of the template numbers.
        const ZydisMnemonicRecord* const record = &MNEMONIC_RECORDS[
            (ZyanU32)(entry & ~ZYDIS_MNEMONIC_RECORD_FLAG) + ZYDIS_FORMATTER_FORM_TEMPLATE(form)];

        // Most instructions take the first slot: a form whose size is implied, unless the force
        // property asks for the letter of a memory operand, and a record with one name. Each
        // other slot takes a call, so that this path stays short in the function that prints the
        // name.
        const ZyanBool first_slot = (record->selector == ZYDIS_MNEMONIC_SELECT_MEMORY) ?
            (!formatter->force_memory_size &&
             (ZydisFormatterHelperGetSizeDecision(formatter, form) == ZYDIS_FORM_SIZE_IMPLIED)) :
            (record->selector == ZYDIS_MNEMONIC_SELECT_ONE);
        if (!first_slot)
        {
            *name = ZydisFormatterHelperGetRecordMnemonic(formatter, context, form, record);
            return ZYAN_STATUS_SUCCESS;
        }
        entry = MNEMONIC_RECORD_NAMES[record->first];
    }

    *name = (const ZydisShortString*)&MNEMONIC_POOL[entry];
    return ZYAN_STATUS_SUCCESS;
}

/* ---------------------------------------------------------------------------------------------- */

/* ============================================================================================== */
/* Formatter functions                                                                            */
/* ============================================================================================== */

/* ---------------------------------------------------------------------------------------------- */
/* Operands                                                                                       */
/* ---------------------------------------------------------------------------------------------- */

ZyanStatus ZydisFormatterBaseFormatOperandREG(const ZydisFormatter* formatter,
    ZydisFormatterBuffer* buffer, ZydisFormatterContext* context);

ZyanStatus ZydisFormatterBaseFormatOperandPTR(const ZydisFormatter* formatter,
    ZydisFormatterBuffer* buffer, ZydisFormatterContext* context);

ZyanStatus ZydisFormatterBaseFormatOperandIMM(const ZydisFormatter* formatter,
    ZydisFormatterBuffer* buffer, ZydisFormatterContext* context);

/* ---------------------------------------------------------------------------------------------- */
/* Elemental tokens                                                                               */
/* ---------------------------------------------------------------------------------------------- */

ZyanStatus ZydisFormatterBasePrintAddressABS(const ZydisFormatter* formatter,
    ZydisFormatterBuffer* buffer, ZydisFormatterContext* context);

ZyanStatus ZydisFormatterBasePrintAddressREL(const ZydisFormatter* formatter,
    ZydisFormatterBuffer* buffer, ZydisFormatterContext* context);

ZyanStatus ZydisFormatterBasePrintIMM(const ZydisFormatter* formatter,
    ZydisFormatterBuffer* buffer, ZydisFormatterContext* context);

/* ---------------------------------------------------------------------------------------------- */
/* Optional tokens                                                                                */
/* ---------------------------------------------------------------------------------------------- */

ZyanStatus ZydisFormatterBasePrintSegment(const ZydisFormatter* formatter,
    ZydisFormatterBuffer* buffer, ZydisFormatterContext* context);

ZyanStatus ZydisFormatterBasePrintPrefixes(const ZydisFormatter* formatter,
    ZydisFormatterBuffer* buffer, ZydisFormatterContext* context);

ZyanStatus ZydisFormatterBasePrintDecorator(const ZydisFormatter* formatter,
    ZydisFormatterBuffer* buffer, ZydisFormatterContext* context, ZydisDecorator decorator);

/* ---------------------------------------------------------------------------------------------- */

/* ============================================================================================== */

#ifdef __cplusplus
}
#endif

#endif // ZYDIS_FORMATTER_BASE_H
