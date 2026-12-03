# Lesson 21 — Glossary

| Term | One line | § |
|---|---|---|
| heap-bug detector | runtime tool catching overflow/UAF/double-free/leak + report | 21.* |
| the four parts | interception + metadata + guarded storage + reporting | 21.1 |
| interception | replace the allocator to see every alloc/free (L8) | 21.1/21.2 |
| out-of-line metadata | per-block record (size/id/state/backtrace) in a side table (L16) | 21.1 |
| allocation backtrace | call stack captured at allocate → "allocated here" (L16) | 21.1/21.3 |
| canary | word past the payload; changed at free ⇒ overflow (L17.2) | 21.3 |
| quarantine | withhold freed memory (or mprotect it) → UAF faults (L17.4) | 21.3 |
| guard page | PROT_NONE page abutting payload → overflow faults at the write (L17.4) | 21.3 |
| state magic | LIVE/FREED record → double-/invalid-free (L16.3) | 21.3 |
| poison on free | overwrite freed bytes (0xDD) → surfaces UAF, clears secrets | 21.3 |
| leak report | live records at exit, with allocation stacks (L16.3) | 21.1/21.3 |
| link-in deployment | compile the detector into the target (needs rebuild) | 21.2 |
| LD_PRELOAD deployment | inject a .so overriding malloc/new on a precompiled binary | 21.2 |
| symbol interposition | ld.so loads the preloaded .so first → its symbols win | 21.2 |
| dlsym bootstrap trap | dlsym(RTLD_NEXT,"malloc") needs malloc → recursion | 21.2 |
| mmap-backed allocator | each alloc is its own mmap region → no dlsym, free guard pages | 21.2 |
| report-and-continue vs abort | log+count more bugs vs stop at first (deny retry) | 21.3 |
| detector vs hardening | test/lab detection vs shipped production defense (L16/17) | 21.5 |
| fuzzer + detector | discovery loop: inputs (L18) + oracle (this) | 21.4/21.5 |
| the writeup | reproduce → root cause → primitive → fix (L18.4) | 21.4 |
