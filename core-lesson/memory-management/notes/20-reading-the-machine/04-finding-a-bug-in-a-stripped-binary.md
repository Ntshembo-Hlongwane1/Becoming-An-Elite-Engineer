# 20.4 — Finding a bug in a stripped binary

This is the exercise and the real RE scenario: you have a **binary with no source and no symbols**, and
you must find the bug. Stripping removes the *names*; it leaves the *code*, the *imports*, and the
*structure* — which is all a reverse engineer needs.

## 1. What stripping removes (and doesn't)

`strip -s` deletes the symbol table (`.symtab`), so function names like `greet`/`main` are gone:
```
nm victim  ->  nm: victim: no symbols
```
But it **cannot** remove what the dynamic linker needs: the **PLT imports** (§20.1 §2). So the
disassembly of a stripped binary still shows:
```
objdump -d victim | grep strcpy
  401050 <strcpy@plt>:
  401174:  call  401050 <strcpy@plt>      ; the vulnerable call site, still named
```
`(measured)` The library imports are **fingerprints of behaviour**: `strcpy`/`strcat`/`sprintf`/`gets`
→ unbounded copies (overflow candidates); `malloc`/`free` → heap logic; `system`/`exec*` → command
execution; `memcpy` with a computed length → size-bug candidate. Grepping `@plt` is the fastest way to
find the interesting code in a binary you can't read the names of.

## 2. The method: fingerprint → function → frame → bug

1. **Find the dangerous import's call sites:** `objdump -d -M intel victim | grep -B20 strcpy@plt` —
   the block above a `call strcpy@plt` is the function that copies.
2. **Read that function's frame (§20.2):** `sub rsp,N` gives the local size; the `lea …,[rbp-x]` feeding
   `strcpy`'s `rdi` (dst) is the destination **buffer** and its offset; the `rsi` (src) is the source.
   A small fixed destination + an external source + no length check = **stack buffer overflow**.
3. **Compute the overflow offset (§20.3 §2):** from the destination buffer's `[rbp-x]` to the saved
   return address at `[rbp+8]`: `x + 8` bytes. (Here `buf` at `rbp-0x10` → `0x10 + 8 = 24`.)
4. **Confirm dynamically (§20.3):** in `gdb`, feed `offset` bytes and watch `RIP` fill with your bytes.
   Finding ⇒ confirmed.

You just found and proved a memory bug in a binary with no source — the RE loop in miniature. Real
targets add scale (thousands of functions — triage by imports and strings first), optimization (§20.2
§3), and no convenient `-O0`; the *method* is the same.

## 3. Why your earlier lessons make this fast
- You recognise the **frame** instantly (Lesson 5 / §20.2) — prologue, locals, epilogue.
- You know the **bug classes** (Lesson 7.5/19) — so `strcpy` into a small frame screams "overflow."
- You know the **primitive** it yields (Lesson 19) — overflow → saved-return-address control.
- You know the **mitigations** to check (Lesson 17) — is there a canary (`__stack_chk_fail` in the
  disasm)? is it PIE? — which tells you whether the bug is exploitable as-is or needs a leak.
Source knowledge is what makes binary reading fast: you're not decoding alien code, you're
recognising patterns you've built.

## 4. The exercise
You get `victim` (stripped) and `victim_hard` (stripped, hardened). Using only `objdump`/`gdb`/
`readelf`/`nm`: find the vulnerable function via `strcpy@plt`, read its frame, determine the overflow
offset to the saved return address, and record that offset. `run.sh` verifies your offset reproduces
`RIP` control on `victim`, and shows `victim_hard`'s canary aborting the same input — so you prove both
the bug and the defense, on a binary, with no symbols.

## Drills
1. On the stripped `victim`, run the §2 method end to end: find the `strcpy@plt` call, read the frame,
   compute the offset, confirm `RIP` control in gdb. Write each step in `WRITEUP.md`.
2. `grep @plt` the stripped binary and list every import. For each, say what behaviour/bug class it
   hints at. Which one led you to the bug?
3. Check `victim_hard` for defenses: find `__stack_chk_fail` and the `fs:0x28` canary load in the
   disasm, and `readelf -h` for `DYN` (PIE). How does each change your exploitation plan?
4. Optional: load `victim` in Ghidra/radare2 and compare its decompilation of the vulnerable function
   to your hand-read. Where does the decompiler help, and where does it mislead?

## My summary
