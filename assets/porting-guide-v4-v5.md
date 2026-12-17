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
  compared the size of the memory operand with the size of its neighbor. `ZYDIS_FORMATTER_PROP_FORCE_SIZE` still
  prints the size of each memory operand.
- `ZydisFormatterFormatOperand` and `ZydisFormatterTokenizeOperand` print a memory operand with the size that the
  formatting of the whole instruction prints, as in `dword ptr [rax]` for the operand of `inc dword ptr [rax]`. The
  operand of a branch behind a keyword keeps its decoded size, since no keyword stands beside it, as in
  `tbyte ptr [rax]` for the operand of `rex64 jmp fword ptr [rax]`.
- Each formatter style prints `data16`, or `data32` in 16-bit code, in front of an instruction whose 66H prefix
  changes its operand size while the rest of the text does not show that size, as in `data16 ret` in Intel style and
  `data16 jz` in AT&T style, and `rex64` in front of a far `call` or `jmp` through memory with a REX.W prefix, as in
  `rex64 jmp fword ptr [rax]`. MASM style prints the name of MASM where MASM has one, as in `pushw 1h` for `66 6A 01`.
- AT&T style prints the instruction names of the GNU assembler, as in `cltq` for `cdqe`, `movsl` for the string form of
  `movsd` and `lretq` for a far return, with a size suffix where the text needs one, as in `incl (%rax)`, and without
  one where the name and the registers imply the size, as in `movss (%rax), %xmm0`. Previously the formatter appended
  a suffix after comparing the size of the memory operand with the size of its neighbor.
- AT&T style prints the operands of `bound`, `enter`, `invlpga`, `invlpgb`, `pvalidate`, `rmpadjust` and `rmpupdate`
  in the Intel order, as in `enter $0x10, $0x00`, which is the order that the GNU assembler reads for each of them but
  `invlpgb`.
- `ZYDIS_FORMATTER_PROP_FORCE_SIZE` in AT&T style adds the size suffix of a memory operand where the instruction name
  has one, as in `movl (%rax), %eax`, and leaves the name of an instruction without a memory operand as it is.
- Intel and MASM style print a far `call` and `jmp` without ` far`, as in `jmp fword ptr [rax]`, and Intel style prints
  a far return as `retf`, as MASM style already did.
- `ZydisMnemonicGetString` and `ZydisMnemonicGetStringWrapped` keep their answer, the mnemonic, which differs from the
  name that AT&T style prints for 169 mnemonics, as for `cdqe`, which AT&T style prints as `cltq`, and from the name
  that Intel style prints for the far `ret` (`retf`) and for `sysret` with REX.W (`sysretq`).
