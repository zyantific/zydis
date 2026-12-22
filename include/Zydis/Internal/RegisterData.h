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

#ifndef ZYDIS_INTERNAL_REGISTERDATA_H
#define ZYDIS_INTERNAL_REGISTERDATA_H

#include <Zycore/Defines.h>
#include <Zycore/Types.h>
#include <Zydis/Register.h>
#include <Zydis/SharedTypes.h>

/* ============================================================================================== */
/* Enums and types                                                                                */
/* ============================================================================================== */

/**
 * Defines the `ZydisRegisterLookupItem` struct.
 */
typedef struct ZydisRegisterLookupItem
{
    /**
     * The register class.
     */
    ZydisRegisterClass class;
    /**
     * The register id.
     */
    ZyanI8 id;
    /**
     * The width of register 16- and 32-bit mode.
     */
    ZydisRegisterWidth width;
    /**
     * The width of register in 64-bit mode.
     */
    ZydisRegisterWidth width64;
} ZydisRegisterLookupItem;

/**
 * Defines the `ZydisRegisterClassLookupItem` struct.
 */
typedef struct ZydisRegisterClassLookupItem_
{
    /**
     * The lowest register of the current class.
     */
    ZydisRegister lo;
    /**
     * The highest register of the current class.
     */
    ZydisRegister hi;
    /**
     * The width of registers of the current class in 16- and 32-bit mode.
     */
    ZydisRegisterWidth width;
    /**
     * The width of registers of the current class in 64-bit mode.
     */
    ZydisRegisterWidth width64;
} ZydisRegisterClassLookupItem;

/* ============================================================================================== */
/* Data tables                                                                                    */
/* ============================================================================================== */

// The declarations have no size, because the definitions would take it over and fill a missing row
// with zeros. `Register.c` checks the row counts against the enums.
extern const ZydisRegisterLookupItem REG_LOOKUP[];
extern const ZydisRegisterClassLookupItem REG_CLASS_LOOKUP[];

/* ============================================================================================== */
/* Functions                                                                                      */
/* ============================================================================================== */

/* ---------------------------------------------------------------------------------------------- */
/* Register                                                                                       */
/* ---------------------------------------------------------------------------------------------- */

/**
 * Returns the id of the specified register.
 *
 * @param   reg The register.
 *
 * @return  The id of the specified register, or -1 if the register is out of range.
 */
ZYAN_INLINE ZyanI8 ZydisRegisterLookupId(ZydisRegister reg)
{
    if ((ZyanUSize)reg > ZYDIS_REGISTER_MAX_VALUE)
    {
        return -1;
    }

    return REG_LOOKUP[reg].id;
}

/**
 * Returns the register-class of the specified register.
 *
 * @param   reg The register.
 *
 * @return  The register-class of the specified register, or `ZYDIS_REGCLASS_INVALID` if the
 *          register is out of range.
 */
ZYAN_INLINE ZydisRegisterClass ZydisRegisterLookupClass(ZydisRegister reg)
{
    if ((ZyanUSize)reg > ZYDIS_REGISTER_MAX_VALUE)
    {
        return ZYDIS_REGCLASS_INVALID;
    }

    return REG_LOOKUP[reg].class;
}

/**
 * Returns the width of the specified register.
 *
 * @param   mode    The active machine mode.
 * @param   reg     The register. The caller has to pass a member of the enum, because the function
 *                  does not check the range.
 *
 * @return  The width of the specified register.
 */
ZYAN_INLINE ZydisRegisterWidth ZydisRegisterLookupWidth(ZydisMachineMode mode, ZydisRegister reg)
{
    return (mode == ZYDIS_MACHINE_MODE_LONG_64)
        ? REG_LOOKUP[reg].width64
        : REG_LOOKUP[reg].width;
}

/* ---------------------------------------------------------------------------------------------- */
/* Register class                                                                                 */
/* ---------------------------------------------------------------------------------------------- */

/**
 * Returns the register specified by the `register_class` and `id` tuple.
 *
 * @param   register_class  The register class. The caller has to pass a member of the enum, because
 *                          the function does not check the range.
 * @param   id              The register id.
 *
 * @return  The register specified by the `register_class` and `id` tuple, or `ZYDIS_REGISTER_NONE`
 *          if the class has no register with this id.
 */
ZYAN_INLINE ZydisRegister ZydisRegisterClassLookupRegister(ZydisRegisterClass register_class,
    ZyanU8 id)
{
    const ZydisRegisterClassLookupItem* item = &REG_CLASS_LOOKUP[register_class];
    if (id <= (item->hi - item->lo))
    {
        return item->lo + id;
    }

    return ZYDIS_REGISTER_NONE;
}

/**
 * Returns the width of the specified register-class.
 *
 * @param   mode            The active machine mode.
 * @param   register_class  The register class.
 *
 * @return  The width of the specified register-class, or 0 if the class is out of range.
 */
ZYAN_INLINE ZydisRegisterWidth ZydisRegisterClassLookupWidth(ZydisMachineMode mode,
    ZydisRegisterClass register_class)
{
    if ((ZyanUSize)register_class > ZYDIS_REGCLASS_MAX_VALUE)
    {
        return 0;
    }

    return (mode == ZYDIS_MACHINE_MODE_LONG_64)
        ? REG_CLASS_LOOKUP[register_class].width64
        : REG_CLASS_LOOKUP[register_class].width;
}

/* ---------------------------------------------------------------------------------------------- */

/* ============================================================================================== */

#endif /* ZYDIS_INTERNAL_REGISTERDATA_H */
