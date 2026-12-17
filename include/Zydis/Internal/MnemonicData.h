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

/**
 * @file
 * Declares the generated mnemonic names: one pool of names, the records of the mnemonics whose
 * name differs between their forms, and one name table per formatter style.
 */

#ifndef ZYDIS_INTERNAL_MNEMONICDATA_H
#define ZYDIS_INTERNAL_MNEMONICDATA_H

#include <Zycore/Types.h>
#include <Zydis/ShortString.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================================== */
/* Name data                                                                                      */
/* ============================================================================================== */

/**
 * The slot of the record follows the address size of the instruction.
 */
#define ZYDIS_MNEMONIC_SELECT_ASZ        0
/**
 * The slot of the record follows the size of the memory operand and the size decision of the
 * form.
 */
#define ZYDIS_MNEMONIC_SELECT_MEMORY     1
/**
 * The record holds one name.
 */
#define ZYDIS_MNEMONIC_SELECT_ONE        2
/**
 * The slot of the record follows the operand size that the text spells.
 */
#define ZYDIS_MNEMONIC_SELECT_OSZ        3
/**
 * The slot of the record follows the operand size that the text spells, and the first slot
 * stands for the default operand size of the form.
 */
#define ZYDIS_MNEMONIC_SELECT_OSZ_PREFIX 4

/**
 * Defines the `ZydisMnemonicRecord` struct.
 *
 * The names of one name template of a mnemonic, as a run of slots in `MNEMONIC_RECORD_NAMES`.
 */
typedef struct ZydisMnemonicRecord_
{
    /**
     * The index of the first slot.
     */
    ZyanU16 first;
    /**
     * The `ZYDIS_MNEMONIC_SELECT_*` value that picks the slot.
     */
    ZyanU8 selector;
} ZydisMnemonicRecord;

/**
 * Tells a name-table entry that holds the index of the first record of its mnemonic from one
 * that holds the offset of a name in `MNEMONIC_POOL`.
 */
#define ZYDIS_MNEMONIC_RECORD_FLAG 0x8000

#define ZYDIS_MNEMONIC_RECORD(selector, first) { first, selector }
#define ZYDIS_MNEMONIC_NAME(offset) (offset)
#define ZYDIS_MNEMONIC_NAME_RECORD(index) (ZYDIS_MNEMONIC_RECORD_FLAG | (index))

/**
 * The names, each as a `ZydisShortString` at its offset.
 */
extern const ZyanU8 MNEMONIC_POOL[];
extern const ZyanU16 MNEMONIC_RECORD_NAMES[];
extern const ZydisMnemonicRecord MNEMONIC_RECORDS[];
extern const ZyanU16 MNEMONIC_NAMES_INTEL[];
extern const ZyanU16 MNEMONIC_NAMES_ATT[];
extern const ZyanU16 MNEMONIC_NAMES_MASM[];

/**
 * Returns the name at the given offset of `MNEMONIC_POOL`.
 *
 * @param   offset  The offset of the name, as a plain name-table entry or a slot of
 *                  `MNEMONIC_RECORD_NAMES` holds it.
 *
 * @return  The name.
 */
ZYAN_INLINE const ZydisShortString* ZydisMnemonicGetPoolName(ZyanU16 offset)
{
    return (const ZydisShortString*)&MNEMONIC_POOL[offset];
}

/* ============================================================================================== */

#ifdef __cplusplus
}
#endif

#endif // ZYDIS_INTERNAL_MNEMONICDATA_H
