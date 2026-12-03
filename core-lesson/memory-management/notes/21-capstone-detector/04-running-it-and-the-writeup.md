# 21.4 — Running it, and the researcher writeup

A detector is a means, not an end: the deliverable is a **found bug, understood and written up**. This
file closes the loop — point the tool at a program, find a real bug, and produce the report that turns
"my tool fired" into a researcher artifact.

## 1. Point it at a real program

Beyond the exercise's buggy target, run the detector on code that matters — your **media-stack**
parsers/demuxers (the Phase-F through-line) and your own earlier exercises:
- **Link-in** for your own code in CI: build the test suite with the detector (or ASan) linked;
  every run is checked.
- **`LD_PRELOAD`** for a dependency or a precompiled tool you want to vet without rebuilding (§21.2).
- Combine with **fuzzing** (Lesson 18): the fuzzer drives inputs, the detector is the oracle — the
  standard discovery loop. Your detector shines where ASan is blind: a parser that allocates from a
  custom pool (Lesson 10.5).

## 2. From a catch to a root cause (reuse Lesson 18.4)

When the detector fires:
1. **Reproduce** deterministically (save the input / the op sequence).
2. **Minimize** to the smallest trigger.
3. **Root-cause** from the report's backtrace(s): the allocation stack says where the object was born;
   the faulting context says what went wrong (an unchecked length, a freed pointer reused, an
   off-by-one). Pull up the source at those frames.
4. **Assess the primitive** honestly (Lesson 19.5): what does the bug give, what still gates impact.

## 3. The writeup (the capstone deliverable)

The artifact that signals "researcher," in the fixed shape (Lesson 18.4 §5):
1. **Summary** — bug class, component, impact, one line.
2. **Environment & reproducer** — build/run commands (detector form, flags), the minimal input.
3. **Detector output** — the report + backtrace(s) that found it.
4. **Root cause** — the specific code and why, citing the stack frames.
5. **Impact / primitive** — Lesson 19.5's honest ceiling.
6. **Fix** — the point fix *and* the class fix (bounds-carrying type Lesson 1/13; RAII Lesson 11/12;
   hardening Lesson 17 that would have blocked it).
7. **Regression** — add the reproducer as a test / fuzz seed.

That document — reproducer + detector output + root cause + impact + fix — is portfolio gold and the
exact output a security team, a maintainer, or a CVE report expects. The exercise's `WRITEUP.md` walks
you through producing one for a bug the detector finds.

## 4. Why this is the capstone
This tool is the synthesis of the entire curriculum: Lesson 1's lengths, Lesson 5's stacks, Lesson 7's
chunks, Lesson 8's interception, Lesson 10's custom-allocator blindness, Lesson 16's metadata, Lesson
17's hardening, Lesson 18's fuzzing oracle, Lesson 19's primitives, Lesson 20's binary reading — all
show up in building and using it. Finishing it means you can **build the microscope, point it at code
(yours or a binary's), and report what you find like a researcher.** That is the systems/security
engineer the whole course was aimed at.

## Drills
1. Build your detector into one of your earlier exercises' tests (link-in) and run; or `LD_PRELOAD` it
   onto a small tool. Did it find anything? If not, fuzz the target under it (Lesson 18) and retry.
2. Take any bug the detector finds (the exercise's, or one in your code) and write the full §3 report —
   including the honest-ceiling impact and both the point and class fixes.
3. Run the detector on a media-stack parser. Compare its output to ASan's on the same input. Where does
   your detector see something ASan doesn't (a custom-pool allocation, Lesson 10.5), and vice-versa?
4. Add the detector (or ASan+UBSan) as a CI gate for your repo: tests must pass *under the detector*.
   What does that guarantee, and what does it still not catch (Lesson 16.5 blind spots)?

## My summary
