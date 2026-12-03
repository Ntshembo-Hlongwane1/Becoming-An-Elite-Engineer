# Lesson 21 — The Capstone: a Heap-Bug Detector (Phase F)

> Status: complete. Exercise: `../../exercises/21-capstone-detector/`.
>
> This is the capstone the whole curriculum pointed at. You assemble four things you already built —
> **interception** (Lesson 8: replace the allocator), **out-of-line metadata + backtraces** (Lesson 16:
> the side table and allocation stacks), **canaries / poison / quarantine / guard pages** (Lesson 17),
> and the **bug classes** you learned to recognise (Lessons 7.5/19) — into one working tool: a heap-bug
> detector that catches overflow, use-after-free, double-free, invalid-free, and leaks, and reports
> each with the allocation backtrace. You build it in **both deployment forms** (Lesson's earlier
> discussion): **link-in** (recompile the target with the detector) and **`LD_PRELOAD`** (drop it on a
> precompiled binary you didn't rebuild). Then you run it on a real program and produce a researcher
> writeup of a bug found end to end. This is the portfolio artifact that says "I build the microscope,"
> and it feeds your media-stack project directly.

This is Phase F, Lesson 4. It is pure assembly of Lessons 8, 16, 17 + the §deployment models discussed
earlier, so it assumes those.

## Ground rules recap
Every claim is quoted or marked **(measured)** (run on your VM — GCC 15.2.0). New sources are reused
from Lessons 16/17; additions in `SOURCES.md`.

## Read in order
1. `01-architecture.md` — the four parts and how they compose into one detector; the data flow from a
   `new`/`malloc` to a violation report.
2. `02-deployment-link-in-vs-preload.md` — the two forms, hands-on: a replacement `operator new`/`delete`
   you link in (needs rebuild) vs an `LD_PRELOAD` `.so` (needs only the binary). Measured: the preload
   `.so` catches an overflow in an unmodified binary that otherwise aborts opaquely.
3. `03-detection-and-reporting.md` — what each mechanism catches and how you report it: canary→overflow,
   quarantine/guard page→UAF, state-magic→double/invalid-free, live table→leaks; backtraces make it
   actionable.
4. `04-running-it-and-the-writeup.md` — point it at a program (your media-stack parser), find a real
   bug, and write the researcher report (the §18.4 shape): reproduce → root cause → primitive → fix.
5. `05-security-view.md` — the detector as the defender's microscope and the researcher's oracle; where
   it (and the stock tools) go blind; CI integration; the capstone's place in your trajectory.
6. `06-glossary.md`.

Then do the exercise: **build the detector core** — a `HeapGuard` that intercepts allocation, records
each block with a backtrace in an out-of-line table, arms a canary, and on free checks the canary
(overflow), the state (double/invalid-free), and poisons; `report()` lists leaks with their allocation
stacks. You wire it (reusing your Lesson-16 table + Lesson-17 canary); `run.sh` tests it **and**
demonstrates the **link-in** and **`LD_PRELOAD`** deployments on a buggy target.

## The one-paragraph picture
A heap-bug detector is interception + metadata + guarded storage + reporting, composed. It **intercepts**
every allocation (Lesson 8) — either by linking a replacement `operator new`/`malloc` into the target,
or by `LD_PRELOAD`ing a shared library that overrides those symbols on a binary you can't rebuild. For
each allocation it keeps **out-of-line metadata** (Lesson 16): size, a unique id, the state (live/
freed), and the **allocation backtrace** (so a report can say *where* the block was born), in a fixed
side table that never routes back through the allocator it hooks. It surrounds the user bytes with a
**canary** (Lesson 17.2) — checked at free to catch **overflow** the sanitizer-blind arena couldn't
(Lesson 10.5) — and it can **quarantine** freed memory (`mprotect PROT_NONE`) or place a **guard page**
(Lesson 17.4) so a **use-after-free** or linear overflow faults at the access. On free it checks the
**state magic** (double-/invalid-free, Lesson 16.3) and **poisons** the bytes; at exit it reports every
still-live block as a **leak** with its allocation stack (Lesson 16.3). That is your own
AddressSanitizer-for-the-heap — and the exact tool your capstone project needs to watch its own
allocators, which stock ASan can't see inside (Lesson 10.5).

## Sources: reused from Lessons 8, 16, 17 (`[ASAN-ALGO]`, `[MAN-backtrace]`, `[SAFELINK]`, `[MAN-mprotect]`,
`[HARDENED-MALLOC]`). No new external sources; this lesson composes prior ones.
