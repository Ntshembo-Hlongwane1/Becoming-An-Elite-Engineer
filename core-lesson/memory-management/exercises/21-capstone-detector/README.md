# Exercise 21 — The capstone: a heap-bug detector

Implement `HeapGuard::allocate` and `HeapGuard::deallocate` in `include/mm/heap_guard.hpp` until
`./run.sh` prints `ALL TESTS PASSED`. Notes: `../../notes/21-capstone-detector/`.

This is the synthesis of the whole curriculum: **interception** (L8) + **out-of-line metadata +
backtraces** (L16) + **canary / poison / state-magic** (L17), composed into a working detector that
catches overflow, double-free, invalid-free, and leaks — and reports each with the allocation stack.

## What you implement (the core — reuse your L16 table + L17 canary)
- **`allocate(n)`** — over-allocate `n + 8` via `std::malloc` (backed by malloc so it never recurses
  when wired into a global `operator new`, L8.4); write the trailing **canary** (`canary_for(p)`);
  capture a **backtrace** (`capture_bt`); record `{p,n,id,LIVE,bt}` in the out-of-line table; return `p`.
- **`deallocate(p)`** — `nullptr`→no-op; look `p` up: FREED→**double-free**, miss→**invalid-free**;
  LIVE→check the canary (**overflow**), **poison** the bytes, mark the record FREED, `std::free(p)`.

Everything else (table, hash/find, `canary_for`, backtrace capture, counters, `report_leaks`) is
provided — it's your Lesson 16/17 work wired up.

## What `run.sh` does (the two deployment forms, hands-on)
1. **Core tests** (your `HeapGuard`): live/leak tracking, canary overflow, double-free, invalid-free,
   clean usage — the graded part, under ASan+UBSan.
2. **Deployment A — `LD_PRELOAD`**: an independent mmap-backed detector `.so` dropped onto a
   **precompiled, unmodified** `buggy` binary — catches the overflow with no rebuild (L21.2). Works
   regardless of your implementation (it's a separate C detector).
3. **Deployment B — link-in**: a replacement `operator new`/`delete` (backed by your `HeapGuard`)
   linked into `buggy_target` — once your core works, it catches the overflow **and reports the leak
   with its allocation backtrace**.

## Why this is the capstone
You built AddressSanitizer-for-the-heap from first principles, in both deployment models, and it sees
what stock ASan can't (your own allocators, L10.5). Then (L21.4 drill) point it at a real program —
your media-stack parser — fuzz it under the detector (L18), and write up any bug you find (reproduce →
root cause → primitive → fix). That artifact is the portfolio piece.

Run: `./run.sh`. Then do the writeup drill and fill `DECISIONS.md`.
