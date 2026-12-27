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
        "lock prefix", ZYDIS_FORMATTER_STYLE_INTEL, ZYDIS_FORMATTER_PROP_UPPERCASE_PREFIXES,
        ZYAN_FALSE, 4, { 0xF0, 0x83, 0x00, 0x01 }, "LOCK add dword ptr [rax], 0x01"
    },
    {
        "rep prefix", ZYDIS_FORMATTER_STYLE_INTEL, ZYDIS_FORMATTER_PROP_UPPERCASE_PREFIXES,
        ZYAN_FALSE, 2, { 0xF3, 0xA4 }, "REP movsb"
    },
    {
        "rex prefix", ZYDIS_FORMATTER_STYLE_INTEL, ZYDIS_FORMATTER_PROP_UPPERCASE_PREFIXES,
        ZYAN_TRUE, 5, { 0x48, 0xF0, 0x83, 0x00, 0x01 }, "REX.W LOCK add dword ptr [rax], 0x01"
    },
    {
        "typecast", ZYDIS_FORMATTER_STYLE_INTEL, ZYDIS_FORMATTER_PROP_UPPERCASE_TYPECASTS,
        ZYAN_FALSE, 4, { 0xF0, 0x83, 0x00, 0x01 }, "lock add DWORD PTR [rax], 0x01"
    },
    {
        "broadcast decorator", ZYDIS_FORMATTER_STYLE_INTEL,
        ZYDIS_FORMATTER_PROP_UPPERCASE_DECORATORS, ZYAN_FALSE, 6,
        { 0x62, 0xF1, 0x74, 0x58, 0x58, 0x00 }, "vaddps zmm0, zmm1, [rax] {1TO16}"
    },
    {
        "rounding decorator", ZYDIS_FORMATTER_STYLE_INTEL,
        ZYDIS_FORMATTER_PROP_UPPERCASE_DECORATORS, ZYAN_FALSE, 6,
        { 0x62, 0xF1, 0x74, 0x18, 0x58, 0xC2 }, "vaddps zmm0, zmm1, zmm2 {RN-SAE}"
    },
    {
        "masm broadcast typecast", ZYDIS_FORMATTER_STYLE_INTEL_MASM,
        ZYDIS_FORMATTER_PROP_UPPERCASE_TYPECASTS, ZYAN_FALSE, 6,
        { 0x62, 0xF1, 0x74, 0x58, 0x58, 0x00 }, "vaddps zmm0, zmm1, DWORD BCST [rax]"
    },
};

typedef struct TypecastSizeTest_
{
    const char* name;
    ZydisFormatterStyle style;
    ZyanU8 length;
    ZyanU8 data[6];
    const char* expected;
} TypecastSizeTest;

// An instruction whose only visible operand is a memory operand has to print the size of that
// operand, because nothing else in the output narrows it down
static const TypecastSizeTest TYPECAST_SIZE_TESTS[] =
{
    {
        "unary byte", ZYDIS_FORMATTER_STYLE_INTEL, 2, { 0xF6, 0x10 }, "not byte ptr [rax]"
    },
    {
        "unary dword", ZYDIS_FORMATTER_STYLE_INTEL, 2, { 0xFF, 0x0E }, "dec dword ptr [rsi]"
    },
    {
        "stack qword", ZYDIS_FORMATTER_STYLE_INTEL, 2, { 0x8F, 0x00 }, "pop qword ptr [rax]"
    },
    {
        "x87 double", ZYDIS_FORMATTER_STYLE_INTEL, 2, { 0xDC, 0x02 }, "fadd qword ptr [rdx]"
    },
    {
        "x87 extended", ZYDIS_FORMATTER_STYLE_INTEL, 2, { 0xDB, 0x2B }, "fld tbyte ptr [rbx]"
    },
    {
        "x87 integer word", ZYDIS_FORMATTER_STYLE_INTEL, 2, { 0xDF, 0x1B },
        "fistp word ptr [rbx]"
    },
    {
        "masm unary byte", ZYDIS_FORMATTER_STYLE_INTEL_MASM, 2, { 0xF6, 0x10 },
        "not byte ptr [rax]"
    },
    // A far branch target keeps the `far` keyword instead of a typecast
    {
        "far branch", ZYDIS_FORMATTER_STYLE_INTEL, 2, { 0xFF, 0x18 }, "call far [rax]"
    },
    // The cache line of `clflush` is a block of elements, not a scalar an assembler can size
    {
        "cache line", ZYDIS_FORMATTER_STYLE_INTEL, 3, { 0x0F, 0xAE, 0x38 }, "clflush [rax]"
    },
    // The `AT&T` suffix is unchanged: gas spells it per mnemonic (`fadds`, `fildll`) and takes
    // none at all for `clflush` or `invlpg`, which a size to suffix mapping cannot express
    {
        "att unary byte", ZYDIS_FORMATTER_STYLE_ATT, 2, { 0xF6, 0x10 }, "not (%rax)"
    },
};

static ZyanStatus SkipOperand(const ZydisFormatter* formatter,
    ZydisFormatterBuffer* buffer, ZydisFormatterContext* context)
{
    ZYAN_UNUSED(formatter);
    ZYAN_UNUSED(buffer);
    return context->operand->id == 1 ? ZYDIS_STATUS_SKIP_TOKEN : ZYAN_STATUS_SUCCESS;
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

    ZyanString string;
    ZYAN_CHECK(ZyanStringInitCustomBuffer(&string, tokenized, OUTPUT_SIZE));
    do
    {
        ZydisTokenType type;
        const char* value;
        ZYAN_CHECK(ZydisFormatterTokenGetValue(token, &type, &value));
        ZYAN_CHECK(ZyanStringAppendFormat(&string, "%s", value));
    } while (ZYAN_SUCCESS(ZydisFormatterTokenNext(&token)));

    return ZYAN_STATUS_SUCCESS;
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
    ZydisDecoder decoder;
    ZYAN_CHECK(ZydisDecoderInit(&decoder, ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64));

    for (ZyanUSize i = 0; i < ZYAN_ARRAY_LENGTH(LETTER_CASE_TESTS); ++i)
    {
        const LetterCaseTest* test = &LETTER_CASE_TESTS[i];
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

static ZyanStatus TestTypecastSize(ZyanBool* passed)
{
    ZydisDecoder decoder;
    ZYAN_CHECK(ZydisDecoderInit(&decoder, ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64));

    for (ZyanUSize i = 0; i < ZYAN_ARRAY_LENGTH(TYPECAST_SIZE_TESTS); ++i)
    {
        const TypecastSizeTest* test = &TYPECAST_SIZE_TESTS[i];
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

int main(void)
{
    ZyanBool passed = ZYAN_TRUE;
    ZYAN_CHECK(TestSkipOperand(&passed));
    ZYAN_CHECK(TestLetterCase(&passed));
    ZYAN_CHECK(TestTypecastSize(&passed));
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
