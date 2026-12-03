# 21.3 — Detection and reporting

A detector is only as useful as its report. This file is how each mechanism catches its bug class and
how you turn a catch into an actionable report — the thing that makes ASan/LSan output valuable
(Lesson 16) and that your tool reproduces.

## 1. Each mechanism → its bug class → when

- **Canary → heap overflow (at free).** A word with a per-block secret value just past the payload
  (Lesson 17.2); if it changed at free, the program wrote out of bounds. Cheap, but detects only at
  free and only linear overflow that crosses it.
- **Guard page / quarantine → overflow & use-after-free (at the access).** `mmap` the block so its
  payload abuts a `PROT_NONE` page → a one-byte linear overflow **faults immediately** (Lesson 17.4);
  on free, `mprotect PROT_NONE` instead of unmapping (**quarantine**) → any **use-after-free** access
  faults at the dereference, not silently. This is how you catch UAF (a canary can't — nothing is
  overwritten).
- **State magic → double-/invalid-free (at free).** The table record's state (`LIVE`/`FREED`): a free
  of a `FREED` record is a **double-free**; a free of a pointer **not in the table** is an
  **invalid-free** (Lesson 16.3 §3).
- **Live table → leaks (at exit).** Every record still `LIVE` at exit is outstanding; report it
  (Lesson 16.3).
- **Poison (0xDD) on free** — makes surviving UAF reads obviously wrong (a `0xDDDD…` pointer faults)
  and clears freed secrets (Lesson 17.2).

## 2. The report: say the class, the object, and the *where*

A catch is useless without context. A good report (Lesson 16/18.4) carries:
- **the bug class** (`heap-buffer-overflow`, `heap-use-after-free`, `double-free`, `memory-leak`);
- **the object** — its size and id;
- **the allocation backtrace** — *where it was allocated* (`backtrace(3)` captured at `allocate`,
  Lesson 16.1); and for UAF/double-free, **the free backtrace** too.

The allocation backtrace is what turns "you leaked 16 bytes" into "you leaked 16 bytes allocated at
`parse_header()` → `read_record()` → `main`" — the line that lets a maintainer fix it. Capture a few
frames per block at allocate; print them with `backtrace_symbols_fd` on a catch. (ASan's reports are
exactly this: faulting access stack + allocation/free stacks.)

## 3. Policy: report-and-continue vs abort

On a catch you choose (Lesson 17.2 §4):
- **abort** — safest in production-adjacent hardening (deny the attacker a second attempt); and in a
  detector, stops at the first bug with a clean report.
- **report-and-continue** — a detector/fuzzing oracle may log and keep going to find more bugs in one
  run (count violations; the exercise uses counters so tests can assert without killing the process).

The exercise's `HeapGuard` records violations into counters and keeps going (testable); a shipping
build would `abort()`.

## 4. What it catches vs ASan (honest)
- **Catches like ASan:** overflow, UAF (with guard page/quarantine), double/invalid-free, leaks — and
  critically, **inside your own allocators** where ASan is blind (Lesson 10.5).
- **Weaker than ASan:** canary-only overflow is detected at free, not at the access, and misses
  non-linear writes that skip the canary; without per-access instrumentation you don't catch reads of
  uninitialised memory (that's MSan) or sub-object overflows. Guard pages catch at-access but cost a
  page per allocation.
- **The point** isn't to beat ASan generally — it's to have a detector *you control and can point at
  code ASan can't see* (custom allocators, Lesson 10.5), and to understand ASan by having built its
  core.

## Drills
1. Add a guard-page mode (`mmap` the block ending at a `PROT_NONE` page) and show it catches a 1-byte
   overflow **at the write** (SIGSEGV) rather than at free. Compare to the canary (when each fires).
2. Implement quarantine (`mprotect PROT_NONE` on free instead of unmap) and show a use-after-free
   **read** now faults. What's the memory cost, and when does the UAF still escape (quarantine full)?
3. Make the report print the allocation backtrace with `backtrace_symbols_fd`. Build the target with
   `-g -rdynamic` and confirm function names appear. What did the backtrace let you say that size alone
   couldn't?
4. Choose abort vs report-and-continue for (a) a CI gate, (b) a fuzzing oracle, (c) a production
   hardening build. Justify each (Lesson 17.2 §4 / 18).

## My summary
