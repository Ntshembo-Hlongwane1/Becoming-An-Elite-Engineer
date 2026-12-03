# 20.1 — The toolkit and the ELF

Reverse engineering starts with *static triage*: what is this file, how is it built, what does it call?
Four command-line tools answer that before you ever run it.

## 1. The static RE toolkit

- **`file`** — one-line identity: ELF? 64-bit? dynamically or statically linked? stripped? PIE?
- **`readelf`** — the ELF structure (§2): headers, sections, dynamic symbols, relocations. The
  ground truth about how the binary is laid out.
- **`nm`** — the symbol table (function/global names) — *if present*. On a stripped binary it prints
  "no symbols" (§20.4), which is itself information.
- **`objdump -d -M intel`** — the disassembly: machine code → assembly, per function. Your primary
  reading tool (§2). (`-M intel` for Intel syntax; `--no-show-raw-insn` to hide the opcode bytes.)
- **`gdb`** — the dynamic tool (§3): run under control, breakpoints, registers, memory.
- (GUIs — **Ghidra**, **IDA**, **radare2/rizin** — add a decompiler and navigation on top of exactly
  these primitives. Learn the CLI first; the concepts transfer.)

## 2. What an ELF binary exposes

An **ELF** (Executable and Linkable Format) file is structured, and RE is largely reading that
structure `[ELF]`:
- **Sections:** `.text` (code), `.data`/`.bss` (globals), `.rodata` (constants/strings), plus metadata.
  `readelf -S` lists them; strings in `.rodata` often reveal behaviour (error messages, formats).
- **The symbol table** (`.symtab`): function/variable names + addresses. `strip` removes it — but
  **not** the dynamic symbols needed for linking (§20.4).
- **The PLT/GOT** (Procedure Linkage Table / Global Offset Table): how the binary calls *shared
  library* functions. Each imported libc function gets a PLT stub, named `strcpy@plt`, `printf@plt`,
  etc. — and these names **survive stripping**, because the dynamic linker needs them. That's why a
  stripped binary still tells you it calls `strcpy` (the §20.4 bug-finding fingerprint).

### (measured) PIE vs non-PIE, via `readelf`
```
readelf -h victim_sym | grep Type:
  Type:                              EXEC (Executable file)
```
`(measured)` An `EXEC` type is a **non-PIE** binary: it loads at a **fixed** base address, so function
and global addresses are constant across runs — no ASLR on the main binary (easy to reason about;
used for the teaching build). A **PIE** binary reports `DYN (Position-Independent Executable)` and is
loaded at a **randomized** base each run (ASLR, Lesson 3.4) — so you work with *offsets* and need a
leak to know absolute addresses. First question in triage: `EXEC` or `DYN`? It changes everything about
how you reference addresses.

## 3. A triage checklist (what you run first, every time)
1. `file ./bin` — arch, linkage, stripped?, PIE?
2. `readelf -h ./bin` — `EXEC` vs `DYN` (PIE); entry point.
3. `readelf -d ./bin` / `checksec` — mitigations: NX, RELRO, stack canary, PIE (Lesson 17.4).
4. `nm ./bin` — symbols, or "no symbols" (stripped).
5. `objdump -d -M intel ./bin | less` — read the code; `strings ./bin` for `.rodata` hints.
6. find the imports: `objdump -d | grep @plt` — what library calls does it make? (parsers, `strcpy`,
   `system`, `malloc`… — the behaviour and the bug surface).

This five-minute pass tells you the binary's shape, its defenses, and where to look — before you read a
single instruction in depth.

## Drills
1. Run the full §3 triage on `victim` (stripped) and `victim_hard` (the exercise builds them). What
   does each step tell you, and where do they differ (symbols, canary, PIE)?
2. Why do `strcpy@plt`/`printf@plt` survive `strip` while `greet`/`main` don't? Tie it to who needs
   each name (the dynamic linker vs the debugger). (§2)
3. `readelf -h` says `EXEC` for the teaching binary and `DYN` for a PIE build. For each, how do you
   refer to a function's address in your notes — absolute or base+offset — and why does PIE need a
   leak (Lesson 3.4)?
4. `strings ./victim` — which `.rodata` constants hint at what the program does? How would format
   strings / error messages guide you to the interesting code in a real target?

## My summary
