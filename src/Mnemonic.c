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

#include <Zydis/Mnemonic.h>
#include <Zydis/Internal/MnemonicData.h>
#include <Generated/EnumMnemonic.inc>

// A name-table entry below the flag is a pool offset.
ZYAN_STATIC_ASSERT(sizeof(MNEMONIC_POOL) <= ZYDIS_MNEMONIC_RECORD_FLAG);
ZYAN_STATIC_ASSERT(ZYAN_ARRAY_LENGTH(MNEMONIC_NAMES_INTEL) == ZYDIS_MNEMONIC_MAX_VALUE + 1);

/* ============================================================================================== */
/* Exported functions                                                                             */
/* ============================================================================================== */

const char* ZydisMnemonicGetString(ZydisMnemonic mnemonic)
{
    const ZydisShortString* string = ZydisMnemonicGetStringWrapped(mnemonic);
    return string ? string->data : ZYAN_NULL;
}

const ZydisShortString* ZydisMnemonicGetStringWrapped(ZydisMnemonic mnemonic)
{
    if ((ZyanUSize)mnemonic >= ZYAN_ARRAY_LENGTH(MNEMONIC_NAMES_INTEL))
    {
        return ZYAN_NULL;
    }

    ZyanU16 entry = MNEMONIC_NAMES_INTEL[mnemonic];
    if (entry & ZYDIS_MNEMONIC_RECORD_FLAG)
    {
        // The generator keeps the first slot of the first record of a mnemonic at the mnemonic.
        entry = MNEMONIC_RECORD_NAMES[MNEMONIC_RECORDS[entry & ~ZYDIS_MNEMONIC_RECORD_FLAG].first];
    }
    return (const ZydisShortString*)&MNEMONIC_POOL[entry];
}

/* ============================================================================================== */
