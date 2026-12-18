# Porting Guide v4 -> v5

### General

- Zydis now requires Zycore `v1.6.0` or newer
- Constants renamed:
  - `ZYDIS_BROADCAST_MODE_INVALID` -> `ZYDIS_BROADCAST_MODE_NONE`
  - `ZYDIS_CONVERSION_MODE_INVALID` -> `ZYDIS_CONVERSION_MODE_NONE`
  - `ZYDIS_MASK_MODE_INVALID` -> `ZYDIS_MASK_MODE_NONE`
  - `ZYDIS_MNEMONIC_PFCPIT1` -> `ZYDIS_MNEMONIC_PFRCPIT1`
  - `ZYDIS_MNEMONIC_PFSQRT` -> `ZYDIS_MNEMONIC_PFRSQRT`
  - `ZYDIS_ROUNDING_MODE_INVALID` -> `ZYDIS_ROUNDING_MODE_NONE`
  - `ZYDIS_SWIZZLE_MODE_INVALID` -> `ZYDIS_SWIZZLE_MODE_NONE`
- Enum changed: `ZydisOperandAction`
  - Constants added: `ZYDIS_OPERAND_ACTION_NONE` (`0`)
    - Marks an operand that the instruction neither reads nor writes
- Enum changed: `ZydisElementType`
  - Constants added: `ZYDIS_ELEMENT_TYPE_BFLOAT4`, `ZYDIS_ELEMENT_TYPE_BFLOAT6`, `ZYDIS_ELEMENT_TYPE_BFLOAT8`,
    `ZYDIS_ELEMENT_TYPE_HFLOAT6`, `ZYDIS_ELEMENT_TYPE_HFLOAT8`
- Enum changed: `ZydisInstructionEncoding`
  - Constants added: `ZYDIS_INSTRUCTION_ENCODING_REX2`
- Enum changed: `ZydisOpcodeMap`
  - Constants added: `ZYDIS_OPCODE_MAP_MIN_VALUE`
  - `ZYDIS_OPCODE_MAP_MAP4` and `ZYDIS_OPCODE_MAP_MAP7` are in use (APX, MSR_IMM, USER_MSR)
- Enums changed by new instructions, ISA sets and registers: `ZydisExceptionClass`, `ZydisInstructionCategory`,
  `ZydisISAExt`, `ZydisISASet`, `ZydisMnemonic`, `ZydisRegister`, `ZydisRegisterClass`, `ZydisRegisterKind`
  - Registers added: `ZYDIS_REGISTER_R16` to `ZYDIS_REGISTER_R31` with their 8-bit (`R16B`), 16-bit (`R16W`) and
    32-bit (`R16D`) forms, `ZYDIS_REGISTER_BSR0` and `ZYDIS_REGISTER_IA32_KERNEL_GS_BASE`
  - Register class and kind added: `ZYDIS_REGCLASS_BSR` and `ZYDIS_REGKIND_BSR`
- Instruction attributes added:
  - `ZYDIS_ATTRIB_HAS_EEVEX` for instructions with the APX extended `EVEX` prefix
  - `ZYDIS_ATTRIB_HAS_REX2` for instructions with the `REX2` prefix
- `ZYDIS_ATTRIB_IS_PRIVILEGED` is now set for privileged instructions of every encoding, and `LGDT`, `ENQCMDS` and
  `VMCALL` now carry it as well
- `ZydisRegisterGetLargestEnclosing` will now return the given register itself for registers that don't have an
  enclosing register. Previously it would return `ZYDIS_REGISTER_NONE` in these cases.
- `ZydisShortString` struct was changed
  - The string data follows the `size` field as the flexible array member `data`, and the struct is no longer packed
    with `#pragma pack`
  - Code that reads `size` and `data` through the pointers that `ZydisMnemonicGetStringWrapped` and
    `ZydisRegisterGetStringWrapped` return needs no change
  - `ZYDIS_MAKE_SHORTSTRING(name, string)` defines a named static object, and `ZYDIS_SHORTSTRING(name)` returns a
    `const ZydisShortString*` to it
- The `ZYDIS_VERSION_MAJOR`, `ZYDIS_VERSION_MINOR`, `ZYDIS_VERSION_PATCH` and `ZYDIS_VERSION_BUILD` macros no longer
  cast their result to `ZyanU16`, and `ZYDIS_VERSION` is an `unsigned long long` literal

### Build

- CMake `3.10` or newer is required
- Zydis can be built with Meson
- The amalgamated header defines `ZYDIS_STATIC_BUILD` and `ZYCORE_STATIC_BUILD` unless `ZYDIS_DYNAMIC_BUILD` is
  defined
  - Projects that build the amalgamated sources as a shared library define `ZYDIS_DYNAMIC_BUILD`

### Decoder

- Enum changed: `ZydisDecoderMode`
  - Constants added: `ZYDIS_DECODER_MODE_APX`, `ZYDIS_DECODER_MODE_IBHF`, `ZYDIS_DECODER_MODE_PREFETCHRST`
- Default decoder modes changed:
  - `ZYDIS_DECODER_MODE_APX`, `ZYDIS_DECODER_MODE_IBHF`, `ZYDIS_DECODER_MODE_PREFETCHRST` and
    `ZYDIS_DECODER_MODE_WBNOINVD` are enabled by default
  - With these modes enabled, the `REX2` prefix and the APX `EVEX` forms decode, `F3 REX.W 0F 1E F8` decodes as
    `ibhf`, `0F 18 /4` decodes as `prefetchrst2` and `F3 0F 09` decodes as `wbnoinvd`
  - Disable a mode with `ZydisDecoderEnableMode` to get the v4 decoding of these encodings back
- `ZYDIS_DECODER_MODE_KNC` now disables the decoding of all `EVEX` (AVX-512) instructions
  - With the `EVEX` extensions of APX, the decoder cannot tell `EVEX` and `MVEX` apart
- `ZydisDecodedInstruction` struct was changed
  - Added field `apx` (`ZydisDecodedInstructionApx`)
    - Contains the APX information of the instruction: `uses_egpr`, `has_nf`, `has_zu`, `has_ppx`, `scc` (the
      source condition code) and `default_flags` (the default flags value)
- `ZydisDecodedInstructionRaw` struct was changed
  - Added field `rex2` (`ZydisDecodedInstructionRawRex2`) to the union of the `REX`, `XOP`, `VEX`, `EVEX` and `MVEX`
    prefix fields
  - Added field `is_address` to the `imm` entries
- `ZydisDecodedInstructionRawEvex` struct was changed
  - The struct tag is now `ZydisDecodedInstructionRawEvex_`, like the tags of the other types
  - Renamed field `R` -> `R3`
  - Renamed field `X` -> `X3`
  - Renamed field `B` -> `B3`
  - Renamed field `R2` -> `R4`
  - Renamed field `V2` -> `V4`
  - Added fields `B4`, `X4`, `U`, `ND`, `NF` and `SCC`
- `ZydisDecodedOperandImm` struct was changed
  - Added field `is_address`
    - Signals that the immediate operand holds an address, as the target of `jmpabs` does
  - Added field `offset`
    - Contains the offset of the immediate data, relative to the beginning of the instruction, in bytes.
  - Added field `size`
    - Contains the physical immediate size, in bits.
- `ZydisDecodedOperandMemDisp_` struct was changed
  - Added field `offset`
    - Contains the offset of the displacement data, relative to the beginning of the instruction, in bytes.
  - Added field `size`
    - Contains the physical displacement size, in bits.
  - Removed field `has_displacement`
    - A `size` of 0 indicates that there is no displacement, effectively replacing the need for `has_displacement`.
- Types added: `ZydisDecodedInstructionApx`, `ZydisDecodedInstructionRawRex2`, `ZydisDefaultFlagsValue` with the
  `ZYDIS_DFV_*` flags, `ZydisSourceConditionCode`
- Constants added: `ZYDIS_BRANCH_TYPE_ABSOLUTE` (used by `jmpabs`), `ZYDIS_INSTR_SEGMENT_REX2`,
  `ZYDIS_STATUS_ILLEGAL_REX2`
- `ZydisDecoderContext` was changed. No guarantees about API or ABI stability were given for this type.
- Decoding behavior changed:
  - Multi-byte `NOP` instructions (`0F 0D` with `ModRM.mod == 3` and `0F 18` to `0F 1F`) report one operand, the
    `ModRM.rm` operand, with `ZYDIS_OPERAND_ACTION_NONE`. In v4 most of them also reported the `ModRM.reg` operand
    and both operands were read. The register forms of `0F 1A` and `0F 1B` name the `ModRM.rm` register.
  - The memory operand of `cldemote`, `invlpg`, the prefetch instructions and the KNC `vprefetch` and `clevict`
    forms reports `ZYDIS_OPERAND_ACTION_NONE` instead of `ZYDIS_OPERAND_ACTION_READ`
  - The mask operand of the AVX512PF `vgatherpf` and `vscatterpf` forms and of the KNC `vgatherpf0hint` and
    `vscatterpf0hint` forms reports `ZYDIS_OPERAND_ACTION_READ` instead of `ZYDIS_OPERAND_ACTION_READWRITE`
  - The register forms of `movss` report a read-write destination
  - The operands of 109 MMX, SSE and 3DNow! mnemonics report the element type and size that the instruction works on
    instead of a general 32-bit or 64-bit integer type

### Encoder

- `ZydisEncoderDecodedInstructionToEncoderRequest` now expects exactly `instruction->operand_count_visible` to be
  passed, not `operand_count_visible` at maximum. Passing a lower value was previously allowed but didn't really
  make much sense at all.
- `ZydisEncoderRequest` struct was changed
  - Added field `evex.no_flags`
    - Requests the APX no-flags form of the instruction
  - Added field `evex.default_flags`
    - Contains the APX default flags value (`ZYDIS_DFV_*`)
- `ZydisEncoderEncodeInstruction` and `ZydisEncoderEncodeInstructionAbsolute` can now return
  `ZYDIS_STATUS_INSTRUCTION_TOO_LONG` when both of these conditions are met:
  - The size of `buffer` is at least `ZYDIS_MAX_INSTRUCTION_LENGTH` bytes
  - The request describes a potentially valid instruction that would be longer than `ZYDIS_MAX_INSTRUCTION_LENGTH`
    bytes (extra prefixes can push some APX instructions over this architectural limit)
- Encoding behavior changed:
  - A `nop` request with one operand encodes as `0F 1F /0`, and a `nop` request with two operands is rejected
  - An `xchg` request that swaps a register with itself encodes as `90`, except for `xchg eax, eax` in 64-bit mode,
    which encodes as `87 C0` because it clears the upper half of `rax`

### Formatter

- Enum changed: `ZydisFormatterProperty`
  - Constants added: `ZYDIS_FORMATTER_PROP_DECO_APX_DFV_USE_IMMEDIATE`, `ZYDIS_FORMATTER_PROP_DECO_APX_NF_USE_SUFFIX`
- Enum changed: `ZydisDecorator`
  - Constants added: `ZYDIS_DECORATOR_APX_DFV`, `ZYDIS_DECORATOR_APX_NF`
  - A custom `ZYDIS_FORMATTER_FUNC_PRINT_DECORATOR` hook receives these two decorators for `EVEX` instructions
- `ZydisFormatter` struct was changed
  - Added fields `deco_apx_nf_use_suffix` and `deco_apx_dfv_use_immediate`
- `ZydisFormatterSetProperty` rejects `ZYDIS_PADDING_AUTO` for `ZYDIS_FORMATTER_PROP_DISP_PADDING` with
  `ZYAN_STATUS_INVALID_ARGUMENT`. In v4 the call succeeded, and formatting a memory operand with a displacement
  failed afterwards.
- `ZydisFormatterBufferGetToken` returns `ZYAN_STATUS_INVALID_OPERATION` for a buffer that holds a plain string
  instead of a token list
- `ZYDIS_FORMATTER_PROP_UPPERCASE_DECORATORS` and `ZYDIS_FORMATTER_PROP_UPPERCASE_TYPECASTS` now take effect, and
  `ZYDIS_FORMATTER_PROP_UPPERCASE_PREFIXES` now applies to the tokenizer functions as well
- Formatting output changed:
  - AT&T: far pointer operands print as `$segment,$offset` (for example `lcall $0x6D4E,$0xE4DDEAAD`)
  - AT&T: indirect branches through a register or memory operand print the `*` marker (for example `call *%rax`)
  - AT&T: the operand size suffix follows `ZYDIS_FORMATTER_PROP_UPPERCASE_MNEMONIC`
  - AT&T: `VSIB` memory operands no longer add a size suffix to the mnemonic
  - MASM: broadcast memory operands print the `bcst` qualifier
  - MASM: far returns print as `retf` and `retfq` instead of `ret far`
  - The `notrack` prefix is printed when `ZYDIS_FORMATTER_PROP_DETAILED_PREFIXES` is enabled

### Utils

- `ZydisCalcAbsoluteAddress` and `ZydisCalcAbsoluteAddressEx` return `ZYAN_STATUS_INVALID_ARGUMENT` for `MIB`
  operands (`bndldx`, `bndstx`)
- `ZydisCalcAbsoluteAddressEx` accepts register operands and returns the register value from the register context

### Changes relevant for language bindings

- The values of these enums changed, because new constants were inserted in front of existing ones:
  - `ZydisElementType` (`ZYDIS_ELEMENT_TYPE_LONGBCD` and `ZYDIS_ELEMENT_TYPE_CC`)
  - `ZydisExceptionClass` (from `ZYDIS_EXCEPTION_CLASS_E1` on)
  - `ZydisInstructionCategory`, `ZydisISAExt`, `ZydisISASet`, `ZydisMnemonic` and `ZydisRegister`
  - `ZydisInstructionSegment` (from `ZYDIS_INSTR_SEGMENT_XOP` on)
  - `ZydisRegisterClass` (from `ZYDIS_REGCLASS_FLAGS` on)
- The status codes from `ZYDIS_STATUS_INVALID_MAP` to `ZYDIS_STATUS_IMPOSSIBLE_INSTRUCTION` moved up by one, and
  `ZYDIS_STATUS_ILLEGAL_REX2` takes the code `0x07`
- New constants were appended to `ZydisBranchType`, `ZydisDecoderMode`, `ZydisDecorator`, `ZydisFormatterProperty`,
  `ZydisInstructionEncoding` and `ZydisRegisterKind`
- `ZYDIS_ATTRIB_HAS_REX2` and `ZYDIS_ATTRIB_HAS_EEVEX` use bits 46 and 47
- The layout of these structs changed: `ZydisDecodedInstruction`, `ZydisDecodedInstructionRaw`,
  `ZydisDecodedInstructionRawEvex`, `ZydisDecodedOperandImm`, `ZydisDecodedOperandMem`, `ZydisDecoderContext`,
  `ZydisEncoderRequest`, `ZydisFormatter`, `ZydisShortString`
