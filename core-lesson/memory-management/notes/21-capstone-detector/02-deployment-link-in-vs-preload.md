# 21.2 — Deployment: link-in vs LD_PRELOAD

You asked earlier exactly how a detector "attaches" to a program. Here are the two forms, hands-on,
with the trade you make choosing each. The detector *core* is identical; only how its symbols reach the
target differs.

## 1. Link-in (needs to rebuild the target)

Compile a replacement `operator new`/`operator delete` (and/or `malloc`/`free`) that calls the detector
core, and **link it into the target** (Lesson 8.4). Build the target with it:

```
g++ target.cpp detector_newdelete.o -o target     # detector linked in
```

Now every `new`/`delete` in `target` flows through the detector. This is the **CI / dev** model (ASan
is this, via `-fsanitize=address`): you own the source, you rebuild, you get the most faithful coverage
(you can also instrument accesses, add guard pages, etc.). Requirement: **source or a buildable target**.

## 2. LD_PRELOAD (needs only the binary)

Build the detector core as a **shared library** that overrides `malloc`/`free`/`operator new`/`delete`,
and inject it at load time (Lesson 16.1 §1) onto an **already-compiled** binary:

```
LD_PRELOAD=./detector.so   ./precompiled_binary       # no rebuild of the binary
```

`ld.so` maps `detector.so` first, so its symbols win resolution and the binary's allocations route to
you — **with no recompilation** (your earlier "bring in a compiled binary and attach the tool" scenario,
done correctly: it's run-time **symbol interposition**, not linking). Requirement: the binary is
**dynamically linked** and uses the standard allocator (Lesson 16.1 §3 caveats: static binaries and
custom allocators evade it; setuid binaries ignore `LD_PRELOAD`).

**The bootstrap trap:** the usual way to get the real `malloc` (`dlsym(RTLD_NEXT,"malloc")`) itself
needs `malloc` → recursion. The clean fix (and what guarantees no recursion): back the detector with
**`mmap`** directly — each allocation is its own `mmap`'d region (Electric-Fence style). No libc malloc,
no `dlsym`, and you get guard pages for free (Lesson 17.4).

### (measured) the preload `.so` catches a bug in an unmodified binary
A precompiled `buggy` program (`malloc(16)` then a 45-byte `strcpy`), **not rebuilt**:
```
LD_PRELOAD=./detector.so ./buggy
  [detector] HEAP BUFFER OVERFLOW detected on free: 16-byte block overflowed
# without the detector, same binary:
  ./buggy  ->  malloc(): corrupted top size / Aborted (exit 134)   # the bug is there but opaque
```
`(measured; the exercise)` The detector, dropped onto a binary it never saw at build time, named the
exact bug (16-byte block overflowed) that glibc otherwise turned into an unhelpful abort. That is the
power of the preload form: **analyze what you can't rebuild.**

## 3. Choosing
| | Link-in | LD_PRELOAD |
|---|---|---|
| needs | source / rebuild | just the (dynamic) binary |
| coverage | fullest (can instrument accesses, globals, stack) | heap allocations via the standard path only |
| backing | can use libc malloc + redzones | mmap-backed (avoids dlsym recursion); guard pages easy |
| use | CI, your own code | third-party / closed binaries, triage |
| blind to | — | static binaries, custom allocators, setuid |

Real tools pick per situation: ASan/LSan link in (CI); Electric Fence / Valgrind-adjacent shims
preload; Valgrind/DBI (Lesson 16.1 §1) go further and need neither. The exercise builds **both** so you
own the whole spectrum.

## Drills
1. Build the detector both ways and run each on the buggy target. Confirm identical detection. Which
   form required rebuilding the target, and which didn't?
2. Explain the `dlsym(RTLD_NEXT,"malloc")` bootstrap recursion, and why an `mmap`-backed detector
   sidesteps it entirely (§2). What capability does mmap-backing hand you for free (Lesson 17.4)?
3. `LD_PRELOAD` your detector onto a *statically-linked* build of the target (`gcc -static`). Does it
   still catch the bug? Why not (Lesson 16.1 §3)?
4. Your media-stack uses a custom pool for some objects (Lesson 10). Which deployment form, and what
   extra work, is needed to watch *those* allocations (Lesson 10.5)?

## My summary
