# Lesson 20 — Reading the Machine: a Reverse-Engineering On-Ramp (Phase F)

> Status: complete. Exercise: `../../exercises/20-reverse-engineering/`.
>
> Your stated #1 goal is to become an elite reverse engineer. Everything so far reasoned about
> **source**; RE reasons about the **binary** — the compiled machine code, with or without symbols.
> The bridge is shorter than it looks, because you already know the target: Lesson 5 taught the stack
> frame and calling convention, Lesson 7 the allocator, Lesson 19 the bug. This lesson teaches you to
> *see those same things in the disassembly* — read a function's prologue/epilogue, map C++ ↔ asm ↔
> the stack frame you studied, watch a stack overflow take the **return address** under a debugger,
> and **find a memory bug in a stripped binary of your own code** using only `objdump`/`gdb`/`readelf`.
> Reading compiled code is the daily skill of RE and 0-day research; this is where source-reasoning
> becomes binary-reasoning.

This is Phase F, Lesson 3. It builds on Lesson 5 (stack & calling convention), 3.4 (NX/ASLR/PIE), 5.5
(stack canary), and 19 (control-flow hijack). Tools: `objdump`, `gdb`, `readelf`, `nm` (all installed;
Ghidra/radare2 are optional GUIs for the same ideas).

## Ground rules recap
Every claim is quoted or marked **(measured)** (real `objdump`/`gdb`/`readelf` output on your VM —
GCC 15.2.0, x86-64). New sources at the bottom and in `SOURCES.md`.

## Read in order
1. `01-the-tools-and-the-elf.md` — the RE toolkit (`file`/`readelf`/`nm`/`objdump`/`gdb`) and what an
   ELF binary exposes: sections, the PLT (library imports survive stripping), PIE vs non-PIE. Measured:
   `readelf` type `EXEC` vs `DYN`.
2. `02-reading-a-function.md` — map C↔asm: the prologue (`push rbp; mov rbp,rsp; sub rsp,N`), locals at
   `[rbp-x]`, args in registers (SysV ABI), the call, `leave; ret`. Measured: `greet()`'s disassembly
   mapped line-by-line to Lesson 5's frame.
3. `03-debugging-and-control-flow-hijack.md` — drive it live in `gdb`: breakpoints, registers, the
   stack; overflow the buffer and watch the saved **return address** become `0x41414141`. Measured:
   28-byte input → `RIP = 0x41414141`; the hardened build → `*** stack smashing detected ***`.
4. `04-finding-a-bug-in-a-stripped-binary.md` — no symbols: locate the vulnerable function by its
   **library-import fingerprint** (`strcpy@plt`) and its frame shape; confirm with `gdb`. The exercise.
5. `05-security-view.md` — RE as the research prerequisite: reconstruct a target's allocator/mitigations
   from its binary; the legal/ethics line; the bridge to real-target work.
6. `06-glossary.md`.

Then do the exercise: **reverse a stripped binary of your own code** — read its disassembly, find the
unbounded copy (the bug) with no symbols, determine the overflow offset to the return address, and
confirm control-flow hijack under `gdb`; then watch the hardened build defeat it. You record the
offset you found; `run.sh` verifies it reproduces `RIP` control.

## The one-paragraph picture
A compiled binary is just the machine's view of the code you wrote. `readelf` shows its structure
(sections, whether it's **PIE**); `objdump -d` disassembles it; `gdb` runs it under your control. You
already know what to look for: a function begins with the **prologue** (`push rbp; mov rbp,rsp; sub
rsp,N` — set up the stack frame of Lesson 5), keeps locals at fixed `[rbp-offset]` slots, passes
arguments in registers per the SysV ABI (`rdi, rsi, rdx, …`), **calls** other functions through the
**PLT** (so even a *stripped* binary still shows `strcpy@plt`, `printf@plt` — the fingerprints of what
it does), and ends with `leave; ret`. Overflow a local buffer and you overwrite the **saved return
address** that `ret` will jump to — under `gdb` you watch `RIP` become your bytes (`0x41414141`), the
control-flow hijack of Lesson 19 seen at the instruction level. Stripping removes the *names* but not
the *code* or the *imports*, so you find a bug by its shape — an unbounded `strcpy` into a small frame
— exactly as a reverse engineer does on software they have no source for. That reading skill is the
foundation of RE and vulnerability research.

## New sources introduced here (also in `SOURCES.md`)
| Key | Source |
|---|---|
| `[SYSV-ABI]` | *System V AMD64 ABI* — argument registers (rdi, rsi, rdx, rcx, r8, r9), stack layout, calling convention. https://gitlab.com/x86-psABIs/x86-64-ABI |
| `[MAN-objdump]` | `objdump(1)` — disassembly (`-d`, `-M intel`). https://man7.org/linux/man-pages/man1/objdump.1.html |
| `[MAN-readelf]` | `readelf(1)` — ELF headers/sections/symbols. https://man7.org/linux/man-pages/man1/readelf.1.html |
| `[GDB]` | GDB manual — breakpoints, `info registers`, `x`, examining the stack. https://sourceware.org/gdb/current/onlinedocs/gdb/ |
| `[ELF]` | *ELF* format (TIS/System V) — object/executable structure, PLT/GOT. https://refspecs.linuxfoundation.org/elf/elf.pdf |
