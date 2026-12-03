# 21.5 — The Security Researcher's View: you built the microscope

The capstone isn't a new attack or defense — it's the realization that you can now **build the tool
everyone else treats as magic**, and therefore wield it, extend it, and trust it. That capability is
what distinguishes a systems/security engineer from a tool user. Three hats, applied to the tool
itself.

## Defender — the detector in the pipeline
- **CI gate:** tests run under the detector (or ASan/UBSan); a violation fails the build. This is how
  memory bugs are kept out of shipped code (Lesson 16.5). Your detector adds the case ASan can't: bugs
  **inside your own allocators** (Lesson 10.5).
- **Triage:** `LD_PRELOAD` it onto a crashing precompiled tool to turn an opaque abort into a named bug
  with a backtrace (§21.2 measured) — without source or a rebuild.
- **Hardening vs detection:** remember the split (Lesson 16/17) — this is a *detector* (test/lab, ~2×+
  cost); the *production* counterpart is the hardening (canaries/guard pages/safe-linking shipped in
  the allocator). Same knowledge, two products.

## Researcher — the detector as the discovery oracle
- **Fuzzer + detector** (Lesson 18) is the discovery engine; your detector is the oracle, and you can
  aim it at targets and allocators stock tools miss. You understand *why* it reports what it does
  because you built its canary/quarantine/table — so you read its output like an author, not a user.
- **Extend where stock tools are blind:** a target ships a custom pool? Add your pool's hooks to the
  detector. Need per-object type info, or a specific allocator's semantics? You can instrument it,
  because interception + metadata + guarded storage are now yours to compose.

## The honest limits (carry them forward)
Your detector is not omniscient (Lesson 16.5 / 21.3): canary-only misses non-linear and at-access bugs;
no per-access shadow means no sub-object or uninitialised-read detection (that's ASan/MSan); it's a
test tool, not production; and it still can't see ABA, logic bugs, or `shared_ptr` cycles as "lost"
(Lessons 15.3/12.3). Knowing what your microscope *doesn't* resolve is as important as what it does —
the same discipline as the honest-ceiling assessment of bugs (Lesson 19.5).

## The trajectory this completes
You set out to (1) reason about memory to the last bit, (2) review code and question the handling,
(3) reproduce/find/research memory bugs. The core curriculum delivered 1 and 2; Phase F delivered 3:
**fuzz to find (18), exploit to understand the primitive (19), reverse to read the binary (20), and
build the detector to catch and report (21).** The capstone is the artifact that ties them — a tool you
built from first principles that embodies the whole course. Point it at your media-stack, keep a
reproducer-and-writeup habit, and you have both the capability and the portfolio of a
systems/security engineer, not a wannabe.

## My summary
