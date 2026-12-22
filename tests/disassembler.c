/***************************************************************************************************

  Zyan Disassembler Library (Zydis)

  Original Author : Florian Bernd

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

#include <Zycore/LibC.h>
#include <Zydis/Zydis.h>

static ZyanBool TestUnusedOperandsAreZeroed(void)
{
    static const ZyanU8 mov_rax_rbx[] = { 0x48, 0x89, 0xD8 };

    ZydisDisassembledInstruction instruction;
    ZYAN_MEMSET(&instruction, 0xCC, sizeof(instruction));
    const ZyanStatus status = ZydisDisassembleIntel(ZYDIS_MACHINE_MODE_LONG_64, 0, mov_rax_rbx,
        sizeof(mov_rax_rbx), &instruction);
    if (!ZYAN_SUCCESS(status) || (instruction.info.operand_count != 2))
    {
        ZYAN_PRINTF("unused operands: status %08X, operand count %u\n", (unsigned)status,
            (unsigned)instruction.info.operand_count);
        return ZYAN_FALSE;
    }

    const ZyanU8* const operands = (const ZyanU8*)instruction.operands;
    for (ZyanUSize i = 2 * sizeof(instruction.operands[0]); i < sizeof(instruction.operands); ++i)
    {
        if (operands[i])
        {
            ZYAN_PRINTF("unused operands: byte %u of `operands` is %02X\n", (unsigned)i,
                (unsigned)operands[i]);
            return ZYAN_FALSE;
        }
    }
    return ZYAN_TRUE;
}

int main(void)
{
    return TestUnusedOperandsAreZeroed() ? EXIT_SUCCESS : EXIT_FAILURE;
}
