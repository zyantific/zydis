# Porting Guide v4 -> v5

### Encoder

- `ZydisRegisterGetLargestEnclosing` will now return the given register itself for registers that don't have
  an enclosing register. Previously it would return `ZYDIS_REGISTER_NONE` in these cases.
- `ZydisEncoderDecodedInstructionToEncoderRequest` now expects exactly `instruction->operand_count_visible` to be
  passed, not `operand_count_visible` at maximum. Passing a lower value was previously allowed but didn't really
  make much sense at all.
  
### Decoder
  
- `ZydisDecodedOperandImm` struct was changed
  - Added field `offset`
    - Contains the offset of the immediate data, relative to the beginning of the instruction, in bytes.
  - Added field `size`
    - Contains the physical immediate size, in bits.
- `ZydisDecodedOperandMemDisp_` struct was changed
  - Added field `offset`
    - Contains the offset of the immediate data, relative to the beginning of the instruction, in bytes.
  - Added field `size`
    - Contains the physical displacement size, in bits.
  - Removed field `has_displacement`
    - A `size` of 0 indicates that there is no displacement, effectively replacing the need for `has_displacement`.
- `ZydisDecodedInstruction` struct was changed
  - Added field `form`
    - Contains the number of the instruction form that the decoder matched. The field is for internal use only: the
      formatter reads it, and its value changes with each regeneration of the data tables and with the features that
      a build disables.

### Formatter

- Intel style prints the size of a memory operand where the text is ambiguous without it, as in `inc dword ptr [rax]`,
  and omits it where the mnemonic and the registers imply it, as in `movss xmm0, [rax]`. Previously the formatter
  compared the size of the memory operand with the size of its neighbour. `ZYDIS_FORMATTER_PROP_FORCE_SIZE` still
  prints the size of each memory operand.
- `ZydisFormatterFormatOperand` and `ZydisFormatterTokenizeOperand` print a memory operand with the size that the
  formatting of the whole instruction prints, as in `dword ptr [rax]` for the operand of `inc dword ptr [rax]`.
- Intel style prints `data16`, or `data32` in 16-bit code, in front of an instruction whose 66H prefix changes its
  operand size while the rest of the text does not show that size, as in `data16 ret`.
