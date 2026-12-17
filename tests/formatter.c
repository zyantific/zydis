/***************************************************************************************************

  Zyan Disassembler Library (Zydis)

  Original Author : astunm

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

#include <Zycore/Format.h>
#include <Zycore/LibC.h>
#include <Zydis/Zydis.h>

#define OUTPUT_SIZE 128

typedef struct LetterCaseTest_
{
    const char* name;
    ZydisMachineMode machine_mode;
    ZydisStackWidth stack_width;
    ZydisFormatterStyle style;
    ZydisFormatterProperty property;
    // The formatter prints REX prefixes only with detailed prefixes enabled.
    ZyanBool detailed_prefixes;
    ZyanU8 length;
    ZyanU8 data[6];
    const char* expected;
} LetterCaseTest;

static const LetterCaseTest LETTER_CASE_TESTS[] =
{
    {
        "lock prefix", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYDIS_FORMATTER_STYLE_INTEL, ZYDIS_FORMATTER_PROP_UPPERCASE_PREFIXES, ZYAN_FALSE, 4,
        { 0xF0, 0x83, 0x00, 0x01 }, "LOCK add dword ptr [rax], 0x01"
    },
    {
        "rep prefix", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYDIS_FORMATTER_STYLE_INTEL, ZYDIS_FORMATTER_PROP_UPPERCASE_PREFIXES, ZYAN_FALSE, 2,
        { 0xF3, 0xA4 }, "REP movsb"
    },
    {
        "rex prefix", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYDIS_FORMATTER_STYLE_INTEL, ZYDIS_FORMATTER_PROP_UPPERCASE_PREFIXES, ZYAN_TRUE, 5,
        { 0x48, 0xF0, 0x83, 0x00, 0x01 }, "REX.W LOCK add dword ptr [rax], 0x01"
    },
    {
        "typecast", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYDIS_FORMATTER_STYLE_INTEL, ZYDIS_FORMATTER_PROP_UPPERCASE_TYPECASTS, ZYAN_FALSE, 4,
        { 0xF0, 0x83, 0x00, 0x01 }, "lock add DWORD PTR [rax], 0x01"
    },
    {
        "broadcast decorator", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYDIS_FORMATTER_STYLE_INTEL, ZYDIS_FORMATTER_PROP_UPPERCASE_DECORATORS, ZYAN_FALSE, 6,
        { 0x62, 0xF1, 0x74, 0x58, 0x58, 0x00 }, "vaddps zmm0, zmm1, [rax] {1TO16}"
    },
    {
        "rounding decorator", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYDIS_FORMATTER_STYLE_INTEL, ZYDIS_FORMATTER_PROP_UPPERCASE_DECORATORS, ZYAN_FALSE, 6,
        { 0x62, 0xF1, 0x74, 0x18, 0x58, 0xC2 }, "vaddps zmm0, zmm1, zmm2 {RN-SAE}"
    },
    {
        "masm broadcast typecast", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYDIS_FORMATTER_STYLE_INTEL_MASM, ZYDIS_FORMATTER_PROP_UPPERCASE_TYPECASTS, ZYAN_FALSE, 6,
        { 0x62, 0xF1, 0x74, 0x58, 0x58, 0x00 }, "vaddps zmm0, zmm1, DWORD BCST [rax]"
    },
    {
        "far call mnemonic", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYDIS_FORMATTER_STYLE_INTEL, ZYDIS_FORMATTER_PROP_UPPERCASE_MNEMONIC, ZYAN_FALSE, 2,
        { 0xFF, 0x18 }, "CALL fword ptr [rax]"
    },
    {
        "masm far return", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYDIS_FORMATTER_STYLE_INTEL_MASM, ZYDIS_FORMATTER_PROP_UPPERCASE_MNEMONIC, ZYAN_FALSE, 1,
        { 0xCB }, "RETF"
    },
    {
        "masm far return with a 64-bit operand", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYDIS_FORMATTER_STYLE_INTEL_MASM, ZYDIS_FORMATTER_PROP_UPPERCASE_MNEMONIC, ZYAN_FALSE, 2,
        { 0x48, 0xCB }, "RETFQ"
    },
    {
        "lower-case rex prefix", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYDIS_FORMATTER_STYLE_INTEL, ZYDIS_FORMATTER_PROP_UPPERCASE_TYPECASTS, ZYAN_TRUE, 5,
        { 0x48, 0xF0, 0x83, 0x00, 0x01 }, "rex.w lock add DWORD PTR [rax], 0x01"
    },
    {
        "operand-size keyword", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYDIS_FORMATTER_STYLE_INTEL, ZYDIS_FORMATTER_PROP_UPPERCASE_PREFIXES, ZYAN_FALSE, 3,
        { 0x66, 0x6A, 0x01 }, "DATA16 push 0x01"
    },
    {
        "32-bit operand-size keyword", ZYDIS_MACHINE_MODE_LEGACY_16, ZYDIS_STACK_WIDTH_16,
        ZYDIS_FORMATTER_STYLE_INTEL, ZYDIS_FORMATTER_PROP_UPPERCASE_PREFIXES, ZYAN_FALSE, 2,
        { 0x66, 0xC3 }, "DATA32 ret"
    },
    {
        "at&t letter under the force property", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYDIS_FORMATTER_STYLE_ATT, ZYDIS_FORMATTER_PROP_FORCE_SIZE, ZYAN_FALSE, 2,
        { 0x8B, 0x00 }, "movl (%rax), %eax"
    },
    {
        "force property without a memory operand", ZYDIS_MACHINE_MODE_LONG_64,
        ZYDIS_STACK_WIDTH_64, ZYDIS_FORMATTER_STYLE_ATT, ZYDIS_FORMATTER_PROP_FORCE_SIZE,
        ZYAN_FALSE, 2, { 0xD9, 0xC1 }, "fld %st1"
    },
    {
        "far branch with the branch size", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYDIS_FORMATTER_STYLE_INTEL, ZYDIS_FORMATTER_PROP_PRINT_BRANCH_SIZE, ZYAN_FALSE, 2,
        { 0xFF, 0x28 }, "jmp fword ptr [rax]"
    },
    {
        "rex.w keyword", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYDIS_FORMATTER_STYLE_INTEL, ZYDIS_FORMATTER_PROP_UPPERCASE_PREFIXES, ZYAN_FALSE, 3,
        { 0x48, 0xFF, 0x28 }, "REX64 jmp fword ptr [rax]"
    },
    {
        "at&t rex.w keyword", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYDIS_FORMATTER_STYLE_ATT, ZYDIS_FORMATTER_PROP_UPPERCASE_PREFIXES, ZYAN_FALSE, 3,
        { 0x48, 0xFF, 0x28 }, "REX64 ljmp *(%rax)"
    },
    {
        "at&t operand-size keyword", ZYDIS_MACHINE_MODE_LEGACY_32, ZYDIS_STACK_WIDTH_32,
        ZYDIS_FORMATTER_STYLE_ATT, ZYDIS_FORMATTER_PROP_UPPERCASE_PREFIXES, ZYAN_FALSE, 5,
        { 0x66, 0x0F, 0x84, 0x00, 0x01 }, "DATA16 jz 0x00000105"
    },
    {
        "at&t 32-bit operand-size keyword", ZYDIS_MACHINE_MODE_LEGACY_16, ZYDIS_STACK_WIDTH_16,
        ZYDIS_FORMATTER_STYLE_ATT, ZYDIS_FORMATTER_PROP_UPPERCASE_PREFIXES, ZYAN_FALSE, 6,
        { 0x66, 0xE9, 0x00, 0x01, 0x00, 0x00 }, "DATA32 jmp 0x0106"
    },
};

typedef struct FormatTest_
{
    const char* name;
    ZydisMachineMode machine_mode;
    ZydisStackWidth stack_width;
    // No MVEX instruction decodes without the decoder mode KNC.
    ZyanBool knc;
    ZydisFormatterStyle style;
    ZyanU8 length;
    ZyanU8 data[6];
    const char* expected;
} FormatTest;

static const FormatTest FORMAT_TESTS[] =
{
    {
        "single memory operand", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64, ZYAN_FALSE,
        ZYDIS_FORMATTER_STYLE_INTEL, 2, { 0xFF, 0x00 }, "inc dword ptr [rax]"
    },
    {
        "size of the register operand", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYAN_FALSE, ZYDIS_FORMATTER_STYLE_INTEL, 5, { 0xF2, 0x48, 0x0F, 0x2A, 0x00 },
        "cvtsi2sd xmm0, qword ptr [rax]"
    },
    {
        "implied size", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64, ZYAN_FALSE,
        ZYDIS_FORMATTER_STYLE_INTEL, 4, { 0xF3, 0x0F, 0x10, 0x00 }, "movss xmm0, [rax]"
    },
    {
        "vex form", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64, ZYAN_FALSE,
        ZYDIS_FORMATTER_STYLE_INTEL, 4, { 0xC5, 0xF9, 0x5A, 0x00 },
        "vcvtpd2ps xmm0, xmmword ptr [rax]"
    },
    {
        "evex form", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64, ZYAN_FALSE,
        ZYDIS_FORMATTER_STYLE_INTEL, 6, { 0x62, 0xF1, 0xFD, 0x08, 0x5A, 0x00 },
        "vcvtpd2ps xmm0, xmmword ptr [rax]"
    },
    {
        "rex2 form", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64, ZYAN_FALSE,
        ZYDIS_FORMATTER_STYLE_INTEL, 4, { 0xD5, 0x00, 0xFF, 0x00 }, "inc dword ptr [rax]"
    },
    {
        "3dnow form", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64, ZYAN_FALSE,
        ZYDIS_FORMATTER_STYLE_INTEL, 4, { 0x0F, 0x0F, 0x00, 0xA0 }, "pfcmpgt mm0, [rax]"
    },
    {
        "xop form", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64, ZYAN_FALSE,
        ZYDIS_FORMATTER_STYLE_INTEL, 5, { 0x8F, 0xE9, 0x78, 0x01, 0x30 }, "blsic eax, [rax]"
    },
#ifndef ZYDIS_DISABLE_KNC
    {
        "mvex form", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64, ZYAN_TRUE,
        ZYDIS_FORMATTER_STYLE_INTEL, 6, { 0x62, 0xF2, 0x79, 0x09, 0xCC, 0x00 },
        "vaddsetsps zmm0 {k1}, zmm0, [rax]"
    },
#endif
    {
        "operand-size keyword in real mode", ZYDIS_MACHINE_MODE_REAL_16, ZYDIS_STACK_WIDTH_16,
        ZYAN_FALSE, ZYDIS_FORMATTER_STYLE_INTEL, 2, { 0x66, 0xC3 }, "data32 ret"
    },
    {
        "operand-size keyword in 16-bit compatibility mode", ZYDIS_MACHINE_MODE_LONG_COMPAT_16,
        ZYDIS_STACK_WIDTH_16, ZYAN_FALSE, ZYDIS_FORMATTER_STYLE_INTEL, 2, { 0x66, 0xC3 },
        "data32 ret"
    },
    {
        "no operand-size keyword in 64-bit mode", ZYDIS_MACHINE_MODE_LONG_64,
        ZYDIS_STACK_WIDTH_64, ZYAN_FALSE, ZYDIS_FORMATTER_STYLE_INTEL, 2, { 0x66, 0xC3 }, "ret"
    },
    {
        "operand-size keyword in masm style", ZYDIS_MACHINE_MODE_LEGACY_32,
        ZYDIS_STACK_WIDTH_32, ZYAN_FALSE, ZYDIS_FORMATTER_STYLE_INTEL_MASM, 2, { 0x66, 0xC3 },
        "data16 ret"
    },
    {
        "at&t letter of a needed size", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYAN_FALSE, ZYDIS_FORMATTER_STYLE_ATT, 2, { 0xFF, 0x00 }, "incl (%rax)"
    },
    {
        "at&t letter of a defaulted size under 66h", ZYDIS_MACHINE_MODE_LONG_64,
        ZYDIS_STACK_WIDTH_64, ZYAN_FALSE, ZYDIS_FORMATTER_STYLE_ATT, 3, { 0x66, 0xFF, 0x30 },
        "pushw (%rax)"
    },
    {
        "at&t letter of a defaulted size without a memory operand", ZYDIS_MACHINE_MODE_LEGACY_16,
        ZYDIS_STACK_WIDTH_16, ZYAN_FALSE, ZYDIS_FORMATTER_STYLE_ATT, 2, { 0x66, 0xC3 }, "retl"
    },
    {
        "at&t defaulted form at the default size", ZYDIS_MACHINE_MODE_LEGACY_16,
        ZYDIS_STACK_WIDTH_16, ZYAN_FALSE, ZYDIS_FORMATTER_STYLE_ATT, 1, { 0xC3 }, "ret"
    },
    {
        "at&t letter at the default operand size", ZYDIS_MACHINE_MODE_LONG_64,
        ZYDIS_STACK_WIDTH_64, ZYAN_FALSE, ZYDIS_FORMATTER_STYLE_ATT, 1, { 0xCB }, "lretl"
    },
    {
        "at&t name of one form", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64, ZYAN_FALSE,
        ZYDIS_FORMATTER_STYLE_ATT, 1, { 0xA5 }, "movsl"
    },
    {
        "at&t address size under 67h", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYAN_FALSE, ZYDIS_FORMATTER_STYLE_ATT, 6, { 0x67, 0xA0, 0x11, 0x22, 0x33, 0x44 },
        "mov 0x44332211, %al"
    },
    {
        "at&t reversed x87 name", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64, ZYAN_FALSE,
        ZYDIS_FORMATTER_STYLE_ATT, 2, { 0xDC, 0xE1 }, "fsub %st0, %st1"
    },
    {
        "intel name of a rex.w form", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYAN_FALSE, ZYDIS_FORMATTER_STYLE_INTEL, 3, { 0x48, 0x0F, 0x07 }, "sysretq"
    },
    {
        "masm name of a form", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64, ZYAN_FALSE,
        ZYDIS_FORMATTER_STYLE_INTEL_MASM, 3, { 0x66, 0x6A, 0x01 }, "pushw 1h"
    },
    {
        "at&t keyword from its own flags", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYAN_FALSE, ZYDIS_FORMATTER_STYLE_ATT, 3, { 0x66, 0xFF, 0x28 }, "ljmpw *(%rax)"
    },
    {
        "intel typecast behind a keyword", ZYDIS_MACHINE_MODE_LEGACY_32, ZYDIS_STACK_WIDTH_32,
        ZYAN_FALSE, ZYDIS_FORMATTER_STYLE_INTEL, 3, { 0x66, 0xFF, 0x28 },
        "data16 jmp fword ptr [eax]"
    },
    {
        "intel typecast behind a keyword without a branch", ZYDIS_MACHINE_MODE_LONG_64,
        ZYDIS_STACK_WIDTH_64, ZYAN_FALSE, ZYDIS_FORMATTER_STYLE_INTEL, 3, { 0x66, 0xD9, 0x30 },
        "data16 fnstenv [rax]"
    },
    {
        "at&t operand order of enter", ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64,
        ZYAN_FALSE, ZYDIS_FORMATTER_STYLE_ATT, 4, { 0xC8, 0x10, 0x00, 0x00 },
        "enter $0x10, $0x00"
    },
};

static ZyanStatus SkipOperand(const ZydisFormatter* formatter,
    ZydisFormatterBuffer* buffer, ZydisFormatterContext* context)
{
    ZYAN_UNUSED(formatter);
    ZYAN_UNUSED(buffer);
    return context->operand->id == 1 ? ZYDIS_STATUS_SKIP_TOKEN : ZYAN_STATUS_SUCCESS;
}

static ZyanStatus JoinTokens(const ZydisFormatterToken* token, char* joined)
{
    ZyanString string;
    ZYAN_CHECK(ZyanStringInitCustomBuffer(&string, joined, OUTPUT_SIZE));
    do
    {
        ZydisTokenType type;
        const char* value;
        ZYAN_CHECK(ZydisFormatterTokenGetValue(token, &type, &value));
        ZYAN_CHECK(ZyanStringAppendFormat(&string, "%s", value));
    } while (ZYAN_SUCCESS(ZydisFormatterTokenNext(&token)));

    return ZYAN_STATUS_SUCCESS;
}

static ZyanStatus FormatAndTokenize(const ZydisFormatter* formatter,
    const ZydisDecodedInstruction* instruction, const ZydisDecodedOperand* operands,
    char* formatted, char* tokenized)
{
    ZYAN_CHECK(ZydisFormatterFormatInstruction(formatter, instruction, operands,
        instruction->operand_count_visible, formatted, OUTPUT_SIZE, 0, ZYAN_NULL));

    ZyanU8 buffer[256];
    const ZydisFormatterToken* token;
    ZYAN_CHECK(ZydisFormatterTokenizeInstruction(formatter, instruction, operands,
        instruction->operand_count_visible, buffer, sizeof(buffer), 0, &token, ZYAN_NULL));

    return JoinTokens(token, tokenized);
}

static ZyanStatus TestSkipOperand(ZyanBool* passed)
{
    const ZyanU8 data[] = { 0x89, 0xD8 };
    ZydisDecoder decoder;
    ZydisDecodedInstruction instruction;
    ZydisDecodedOperand operands[ZYDIS_MAX_OPERAND_COUNT];
    ZYAN_CHECK(ZydisDecoderInit(&decoder, ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64));
    ZYAN_CHECK(ZydisDecoderDecodeFull(&decoder, data, sizeof(data), &instruction, operands));

    for (ZydisFormatterStyle style = ZYDIS_FORMATTER_STYLE_ATT;
        style <= ZYDIS_FORMATTER_STYLE_INTEL; ++style)
    {
        const ZydisFormatterFunction hooks[] =
        {
            ZYDIS_FORMATTER_FUNC_PRE_OPERAND,
            ZYDIS_FORMATTER_FUNC_POST_OPERAND
        };
        for (ZyanUSize i = 0; i < ZYAN_ARRAY_LENGTH(hooks); ++i)
        {
            ZydisFormatter formatter;
            ZYAN_CHECK(ZydisFormatterInit(&formatter, style));
            ZydisFormatterFunc callback = &SkipOperand;
            ZYAN_CHECK(ZydisFormatterSetHook(&formatter, hooks[i], (const void**)&callback));

            char formatted[OUTPUT_SIZE];
            char tokenized[OUTPUT_SIZE];
            ZYAN_CHECK(FormatAndTokenize(&formatter, &instruction, operands, formatted,
                tokenized));

            const char* expected = style == ZYDIS_FORMATTER_STYLE_ATT ? "mov %eax" : "mov eax";
            if (ZYAN_STRCMP(formatted, expected) || ZYAN_STRCMP(tokenized, expected))
            {
                ZYAN_PRINTF("Style %u, hook %u: expected '%s', formatted '%s', tokenized '%s'\n",
                    style, hooks[i], expected, formatted, tokenized);
                *passed = ZYAN_FALSE;
            }
        }
    }
    return ZYAN_STATUS_SUCCESS;
}

static ZyanStatus TestLetterCase(ZyanBool* passed)
{
    for (ZyanUSize i = 0; i < ZYAN_ARRAY_LENGTH(LETTER_CASE_TESTS); ++i)
    {
        const LetterCaseTest* test = &LETTER_CASE_TESTS[i];
        ZydisDecoder decoder;
        ZYAN_CHECK(ZydisDecoderInit(&decoder, test->machine_mode, test->stack_width));
        ZydisDecodedInstruction instruction;
        ZydisDecodedOperand operands[ZYDIS_MAX_OPERAND_COUNT];
        ZYAN_CHECK(ZydisDecoderDecodeFull(&decoder, test->data, test->length, &instruction,
            operands));

        ZydisFormatter formatter;
        ZYAN_CHECK(ZydisFormatterInit(&formatter, test->style));
        ZYAN_CHECK(ZydisFormatterSetProperty(&formatter, test->property, ZYAN_TRUE));
        ZYAN_CHECK(ZydisFormatterSetProperty(&formatter, ZYDIS_FORMATTER_PROP_DETAILED_PREFIXES,
            test->detailed_prefixes));

        char formatted[OUTPUT_SIZE];
        char tokenized[OUTPUT_SIZE];
        ZYAN_CHECK(FormatAndTokenize(&formatter, &instruction, operands, formatted, tokenized));

        if (ZYAN_STRCMP(formatted, test->expected) || ZYAN_STRCMP(tokenized, test->expected))
        {
            ZYAN_PRINTF("%s: expected '%s', formatted '%s', tokenized '%s'\n", test->name,
                test->expected, formatted, tokenized);
            *passed = ZYAN_FALSE;
        }
    }
    return ZYAN_STATUS_SUCCESS;
}

static ZyanStatus Test3DNowForm(ZyanBool* passed)
{
    // The two differ in the suffix opcode behind the ModRM byte alone.
    const ZyanU8 pfadd[] = { 0x0F, 0x0F, 0xC1, 0x9E };
    const ZyanU8 pfsub[] = { 0x0F, 0x0F, 0xC1, 0x9A };
    ZydisDecoder decoder;
    ZYAN_CHECK(ZydisDecoderInit(&decoder, ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64));
    ZydisDecodedInstruction first;
    ZydisDecodedInstruction second;
    ZYAN_CHECK(ZydisDecoderDecodeInstruction(&decoder, ZYAN_NULL, pfadd, sizeof(pfadd), &first));
    ZYAN_CHECK(ZydisDecoderDecodeInstruction(&decoder, ZYAN_NULL, pfsub, sizeof(pfsub), &second));

    if (first.form == second.form)
    {
        ZYAN_PRINTF("3DNow! form: pfadd and pfsub share the form %u\n", (unsigned)first.form);
        *passed = ZYAN_FALSE;
    }
    return ZYAN_STATUS_SUCCESS;
}

static ZyanStatus TestFormat(ZyanBool* passed)
{
    for (ZyanUSize i = 0; i < ZYAN_ARRAY_LENGTH(FORMAT_TESTS); ++i)
    {
        const FormatTest* test = &FORMAT_TESTS[i];
        ZydisDecoder decoder;
        ZYAN_CHECK(ZydisDecoderInit(&decoder, test->machine_mode, test->stack_width));
        if (test->knc)
        {
            ZYAN_CHECK(ZydisDecoderEnableMode(&decoder, ZYDIS_DECODER_MODE_KNC, ZYAN_TRUE));
        }
        ZydisDecodedInstruction instruction;
        ZydisDecodedOperand operands[ZYDIS_MAX_OPERAND_COUNT];
        ZYAN_CHECK(ZydisDecoderDecodeFull(&decoder, test->data, test->length, &instruction,
            operands));

        ZydisFormatter formatter;
        ZYAN_CHECK(ZydisFormatterInit(&formatter, test->style));

        char formatted[OUTPUT_SIZE];
        char tokenized[OUTPUT_SIZE];
        ZYAN_CHECK(FormatAndTokenize(&formatter, &instruction, operands, formatted, tokenized));

        if (ZYAN_STRCMP(formatted, test->expected) || ZYAN_STRCMP(tokenized, test->expected))
        {
            ZYAN_PRINTF("%s: expected '%s', formatted '%s', tokenized '%s'\n", test->name,
                test->expected, formatted, tokenized);
            *passed = ZYAN_FALSE;
        }
    }
    return ZYAN_STATUS_SUCCESS;
}

static ZyanStatus TestFormatOperandAlone(ZyanBool* passed)
{
    static const struct
    {
        ZyanU8 length;
        ZyanU8 data[3];
        const char* expected;
    } TESTS[] =
    {
        { 2, { 0xFF, 0x00 }, "dword ptr [rax]" },
        { 3, { 0x48, 0xFF, 0x28 }, "tbyte ptr [rax]" },
    };

    ZydisDecoder decoder;
    ZYAN_CHECK(ZydisDecoderInit(&decoder, ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64));

    ZydisFormatter formatter;
    ZYAN_CHECK(ZydisFormatterInit(&formatter, ZYDIS_FORMATTER_STYLE_INTEL));

    for (ZyanUSize i = 0; i < ZYAN_ARRAY_LENGTH(TESTS); ++i)
    {
        ZydisDecodedInstruction instruction;
        ZydisDecodedOperand operands[ZYDIS_MAX_OPERAND_COUNT];
        ZYAN_CHECK(ZydisDecoderDecodeFull(&decoder, TESTS[i].data, TESTS[i].length, &instruction,
            operands));

        char formatted[OUTPUT_SIZE];
        ZYAN_CHECK(ZydisFormatterFormatOperand(&formatter, &instruction, &operands[0], formatted,
            OUTPUT_SIZE, 0, ZYAN_NULL));

        ZyanU8 buffer[256];
        const ZydisFormatterToken* token;
        ZYAN_CHECK(ZydisFormatterTokenizeOperand(&formatter, &instruction, &operands[0], buffer,
            sizeof(buffer), 0, &token, ZYAN_NULL));
        char tokenized[OUTPUT_SIZE];
        ZYAN_CHECK(JoinTokens(token, tokenized));

        const char* expected = TESTS[i].expected;
        if (ZYAN_STRCMP(formatted, expected) || ZYAN_STRCMP(tokenized, expected))
        {
            ZYAN_PRINTF("Operand alone: expected '%s', formatted '%s', tokenized '%s'\n",
                expected, formatted, tokenized);
            *passed = ZYAN_FALSE;
        }
    }
    return ZYAN_STATUS_SUCCESS;
}

static ZyanStatus TestFormBehindTable(ZyanBool* passed)
{
    const ZyanU8 data[] = { 0xFF, 0x00 };
    ZydisDecoder decoder;
    ZydisDecodedInstruction instruction;
    ZydisDecodedOperand operands[ZYDIS_MAX_OPERAND_COUNT];
    ZYAN_CHECK(ZydisDecoderInit(&decoder, ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64));
    ZYAN_CHECK(ZydisDecoderDecodeFull(&decoder, data, sizeof(data), &instruction, operands));
    instruction.form = 0xFFFF;

    ZydisFormatter formatter;
    ZYAN_CHECK(ZydisFormatterInit(&formatter, ZYDIS_FORMATTER_STYLE_INTEL));

    char formatted[OUTPUT_SIZE];
    const ZyanStatus status = ZydisFormatterFormatInstruction(&formatter, &instruction, operands,
        instruction.operand_count_visible, formatted, OUTPUT_SIZE, 0, ZYAN_NULL);
    if (status != ZYAN_STATUS_INVALID_ARGUMENT)
    {
        ZYAN_PRINTF("Form behind the table: expected status 0x%08X, got 0x%08X\n",
            (unsigned)ZYAN_STATUS_INVALID_ARGUMENT, (unsigned)status);
        *passed = ZYAN_FALSE;
    }
    return ZYAN_STATUS_SUCCESS;
}

static ZyanStatus TestMnemonicString(ZyanBool* passed)
{
    const char* last = ZydisMnemonicGetString(ZYDIS_MNEMONIC_MAX_VALUE);
    if (!last || ZYAN_STRCMP(last, "xtest"))
    {
        ZYAN_PRINTF("Mnemonic string: expected 'xtest' for the last mnemonic, got '%s'\n",
            last ? last : "(null)");
        *passed = ZYAN_FALSE;
    }
    if (ZydisMnemonicGetString((ZydisMnemonic)(ZYDIS_MNEMONIC_MAX_VALUE + 1)))
    {
        ZYAN_PRINTF("Mnemonic string: expected no string behind the last mnemonic\n");
        *passed = ZYAN_FALSE;
    }
    return ZYAN_STATUS_SUCCESS;
}

int main(void)
{
    ZyanBool passed = ZYAN_TRUE;
    ZYAN_CHECK(TestSkipOperand(&passed));
    ZYAN_CHECK(TestLetterCase(&passed));
    ZYAN_CHECK(Test3DNowForm(&passed));
    ZYAN_CHECK(TestFormat(&passed));
    ZYAN_CHECK(TestFormatOperandAlone(&passed));
    ZYAN_CHECK(TestFormBehindTable(&passed));
    ZYAN_CHECK(TestMnemonicString(&passed));
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
