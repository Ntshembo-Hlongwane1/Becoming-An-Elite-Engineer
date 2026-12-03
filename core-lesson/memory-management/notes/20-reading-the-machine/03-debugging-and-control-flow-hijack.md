# 20.3 — Driving it live in gdb: the control-flow hijack

Static reading (§20.2) tells you what the code *should* do; the debugger shows what it *does*. This
file is the dynamic half: breakpoints, registers, the stack — and watching a stack overflow turn the
saved **return address** into your bytes, the Lesson-19 hijack at the instruction level.

## 1. gdb essentials (the RE subset)

- `gdb --args ./bin ARGS` — load with arguments; `run` (`r`) to start.
- `break greet` / `break *0x401156` — breakpoint by symbol or address; `continue` (`c`).
- `info registers` (`i r`) — all registers; `info registers rip rsp rbp` — just those.
- `x/8gx $rsp` — examine 8 giant (8-byte) hex words at the stack pointer (inspect the frame).
- `x/20i $pc` — disassemble 20 instructions at the program counter.
- `bt` — backtrace (the call chain, reconstructed from saved frame pointers / return addresses).
- `-batch -ex '...'` — script gdb non-interactively (what the exercise's `run.sh` uses).

## 2. The stack frame, live

Break at `greet` after the prologue and look at the stack with `x/8gx $rbp`:
- `[rbp]` holds the **saved RBP** (the caller's frame pointer);
- `[rbp+8]` holds the **saved return address** — the address `ret` will jump back to (into `main`);
- `[rbp-0x10]` is `buf`.

This is Lesson 5's frame diagram, now as real memory you can read. The distance from `buf` to
`[rbp+8]` is the **overflow offset** to the return address: `0x10` (buf→rbp) + `8` (saved rbp) = **24
bytes**, so byte 25 onward overwrites the saved return address.

## 3. (measured) the overflow takes RIP

Feed inputs of increasing length and watch `RIP` at the crash (`gdb -batch -ex run -ex 'printf "%p",$pc'`):
```
24 bytes -> RIP = 0x7fffffffd918   (a real return address — not yet overwritten)
28 bytes -> RIP = 0x41414141       (we overwrote the saved return address with 'AAAA')
30 bytes -> RIP = 0x414141414141   (six bytes of control)
```
`(measured)` At **28 bytes** the saved return address becomes `0x41414141`: when `greet` executes
`ret`, it pops *our bytes* into `RIP` and the CPU tries to execute at `0x41414141`. **We control the
instruction pointer** — the Lesson-19 control-flow hijack, seen at the hardware level. (A real exploit
replaces the `0x41414141` with the address of chosen code — a `win()` function, or a ROP chain past
NX, Lesson 17.4; here we just prove control.)

This is also the canonical **offset-finding** task of exploitation: determine exactly how many bytes
reach the return address (here 24 to start, 28 for the first 4 controlled bytes). You'll record that
offset in the exercise, and `run.sh` confirms it reproduces `RIP` control.

## 4. (measured) the hardened build stops it

Rebuild with the stack canary + PIE (`-fstack-protector-all -fpie -pie`) and feed the same 40 bytes:
```
*** stack smashing detected ***: terminated
```
`(measured)` The **canary** (Lesson 5.5 / 17.2) — a random value the compiler places between `buf` and
the saved return address, checked in the epilogue before `ret` — was trampled by the overflow, so the
program aborts *before* `ret` instead of returning to attacker bytes. The hijack is converted into a
clean crash (DoS, not RCE). PIE additionally randomizes the addresses so even the `0x41414141` target
would be useless without a leak (Lesson 3.4). Same bug, defended binary, no control.

## 5. The workflow, assembled
RE a crashing input end to end:
1. **Static:** `objdump` the function, find the buffer and the unbounded copy (§20.2).
2. **Dynamic:** `gdb --args`, break at the function, `x/8gx $rbp` to see the frame and the saved return
   address.
3. **Offset:** increase the input until `RIP` first fills with your bytes — that's the offset.
4. **Confirm control:** `RIP = 0x4141…` ⇒ hijack; then (real work) pick a target and a chain.
5. **Check defenses:** repeat on the hardened build — canary/PIE/NX change "control" into "crash."

## Drills
1. In gdb, break at `greet`, run `x/8gx $rbp`, and identify the saved RBP and saved return address
   slots. Confirm the return address points into `main` (`info symbol` on it, on the symbolized build).
2. Reproduce the §3 sweep. Why does 24 give a real address but 28 gives `0x41414141`? Compute the
   offset from the frame (§2) and check it matches.
3. Run the same input on `victim_hard`. Where exactly (which instruction) does the canary check happen
   — disassemble the epilogue and find the `xor`/compare against `fs:0x28` and the call to
   `__stack_chk_fail`.
4. `bt` at the crash on the vulnerable build is garbage once RIP is `0x4141…`. Why? What does that tell
   you about how `bt` reconstructs the call chain (saved rbp/return addresses — now overwritten)?

## My summary
