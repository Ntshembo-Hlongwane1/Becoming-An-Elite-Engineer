# 20.2 — Reading a function: C ↔ asm ↔ the frame

This is the core RE skill, and you have a head start: Lesson 5 taught the stack frame and calling
convention from the C++ side. Here you see the *same frame* in the disassembly. Once you can map a
function's prologue, locals, args, calls, and epilogue, you can read any compiled function.

## 1. The source

```c
static void greet(const char* name) {
    char buf[16];
    strcpy(buf, name);
    printf("hello, %s\n", buf);
}
```

## 2. The disassembly (measured, `objdump -d -M intel`)
```
greet:
  endbr64                              ; CET landing pad (ignore for now)
  push   rbp                           ; save caller's frame pointer         ┐ PROLOGUE
  mov    rbp,rsp                       ; set up our frame pointer            │ (Lesson 5 §2)
  sub    rsp,0x20                      ; reserve 32 bytes of locals          ┘
  mov    QWORD PTR [rbp-0x18],rdi      ; spill arg `name` (rdi) to a local   ← SysV ABI: 1st arg in RDI
  mov    rdx,QWORD PTR [rbp-0x18]      ; rdx = name
  lea    rax,[rbp-0x10]                ; rax = &buf   (buf is at rbp-0x10)    ← the 16-byte local
  mov    rsi,rdx                       ; 2nd arg (src) = name                ┐ set up strcpy(buf, name)
  mov    rdi,rax                       ; 1st arg (dst) = &buf                │ SysV: rdi, rsi
  call   strcpy@plt                    ; call libc strcpy (via the PLT)      ┘ ← the BUG: no bounds check
  lea    rax,[rbp-0x10]                ; &buf again
  ... (set up printf args rdi,rsi) ...
  call   printf@plt
  nop
  leave                                ; mov rsp,rbp ; pop rbp  (tear down)  ┐ EPILOGUE
  ret                                  ; pop saved return address into RIP   ┘ (Lesson 5 §2–§3)
```
`(measured)` Every line maps to something you already know:

- **Prologue** `push rbp; mov rbp,rsp; sub rsp,0x20` — exactly Lesson 5's "save old frame pointer,
  establish a new frame, reserve space for locals." The `0x20` (32) is the local area size.
- **Locals by offset:** `buf` lives at `[rbp-0x10]` (you see every use as `lea …,[rbp-0x10]`); the
  spilled argument at `[rbp-0x18]`. In a stripped binary you don't get the *name* `buf`, but you see a
  16-byte region at `rbp-0x10` that a copy writes into — that's enough.
- **Arguments in registers (SysV AMD64 ABI `[SYSV-ABI]`):** integer/pointer args go in
  **`rdi, rsi, rdx, rcx, r8, r9`**, left to right. So `strcpy(buf, name)` is "`rdi=&buf`, `rsi=name`,
  `call strcpy`." Reading argument setup backward from a `call` tells you the function's arguments.
- **Calls via the PLT:** `call strcpy@plt` — a library import (§20.1 §2), visible even when stripped.
- **Epilogue** `leave; ret` — `leave` undoes the frame (`mov rsp,rbp; pop rbp`), `ret` pops the saved
  return address into `RIP`. This `ret` is the target of the Lesson-19 hijack (§20.3).

## 3. The reading method (generalise it)
To understand any function from disassembly:
1. **Frame size:** read `sub rsp,N` — how much local space.
2. **Locals:** note the `[rbp-x]` (or `[rsp+x]`) slots that get written/read; infer buffers (regions a
   loop or copy fills) vs scalars.
3. **Arguments:** at each `call`, read the `rdi/rsi/rdx/...` setup just above it → the callee's args.
4. **Calls:** `@plt` names tell you *what it does* (string ops, allocation, `system`, I/O). This is the
   fastest way to find interesting behaviour and bugs.
5. **Control flow:** `cmp`/`test` + `jcc` are the `if`/loops; follow the jumps to reconstruct the logic.
6. **Epilogue:** `leave/ret` or `add rsp,N; ret` — where the frame is torn down.

At `-O0` (the teaching build) this mapping is almost one-to-one. At `-O2` the compiler inlines,
reorders, keeps locals in registers, and merges blocks — reading optimized code is harder and is the
real RE skill you grow into; starting at `-O0` on code you wrote builds the vocabulary.

## Drills
1. Disassemble `greet` yourself (`objdump -d -M intel victim_sym`) and annotate every line as in §2.
   Which instruction is the bug, and how do you know (no bounds check before the copy)?
2. From the `call strcpy@plt` site, read the argument setup and state `strcpy`'s two arguments. Then do
   the same for the `printf@plt` call — what are its args?
3. Rebuild `victim` at `-O2` and diff the disassembly of `greet` vs `-O0`. What did the optimizer do
   (inline? keep `buf` in a register? merge blocks?)? Why is `-O2` harder to read?
4. In the stripped binary, `buf`'s name is gone. Describe `buf` using only what the disassembly shows
   (offset from `rbp`, size inferred from the frame and the copy) — the way a reverse engineer would
   note it.

## My summary
