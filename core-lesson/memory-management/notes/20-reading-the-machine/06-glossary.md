# Lesson 20 — Glossary

| Term | One line | § |
|---|---|---|
| reverse engineering (RE) | understanding a program from its binary, not its source | 20.* |
| ELF | the Linux executable/object format (sections, symbols, PLT/GOT) | 20.1 |
| `readelf` | dumps ELF headers/sections/symbols | 20.1 |
| `objdump -d` | disassembles machine code to assembly | 20.1/20.2 |
| `nm` | lists symbols (or "no symbols" if stripped) | 20.1/20.4 |
| `gdb` | run under control: breakpoints, registers, memory | 20.3 |
| section (.text/.data/.rodata) | code / globals / constants+strings | 20.1 |
| symbol table (.symtab) | function/variable names; removed by strip | 20.1/20.4 |
| PLT / GOT | how imported library functions are called/resolved | 20.1 |
| `strcpy@plt` | an import stub; survives stripping → behaviour fingerprint | 20.1/20.4 |
| EXEC vs DYN | non-PIE (fixed base) vs PIE (randomized base, ASLR) | 20.1 |
| triage | file/readelf/nm/objdump/strings first pass | 20.1 |
| prologue | `push rbp; mov rbp,rsp; sub rsp,N` (set up frame) | 20.2 |
| epilogue | `leave; ret` (tear down frame, return) | 20.2 |
| local at [rbp-x] | a stack variable at a fixed offset in the frame | 20.2 |
| SysV AMD64 ABI | integer args in rdi, rsi, rdx, rcx, r8, r9 | 20.2 |
| reading args backward | read rdi/rsi/… setup above a `call` → the callee's args | 20.2 |
| saved return address | `[rbp+8]`; what `ret` pops into RIP | 20.3 |
| overflow offset | bytes from a buffer to the saved return address | 20.3/20.4 |
| control-flow hijack | overflow sets saved return addr → RIP = attacker bytes | 20.3 |
| stack canary (`__stack_chk_fail`, fs:0x28) | value checked before `ret`; aborts on smash | 20.3 |
| stripped-binary bug-finding | locate the bug by import fingerprints + frame shape | 20.4 |
| decompiler (Ghidra/IDA) | reconstructs C-like source from the binary (scale) | 20.1/20.5 |
| mitigation reconstruction | read a target's NX/PIE/canary/CFI/allocator from its binary | 20.5 |
