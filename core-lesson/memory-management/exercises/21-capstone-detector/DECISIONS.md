# Decisions (one line each: decision — why — source)

## backed by std::malloc (not ::operator new) — avoid recursion when wired into global new (L8.4/16.1)

## trailing canary (per-block, secret-derived) — overflow detection at free (L17.2)

## out-of-line table keyed by ptr; FREED records kept — double- vs invalid-free (L16.3)

## backtrace captured at allocate — makes leak/overflow reports actionable "allocated here" (L16.1)

## poison-on-free (0xDD) — surfaces UAF, clears secrets (L17.2)

## report-and-continue (counters) vs abort — detector counts to let tests assert; prod would abort (L17.2/21.3)

## deployment A (LD_PRELOAD, mmap-backed) vs B (link-in, operator new) — which needs a rebuild (L21.2)

## writeup drill: a real bug found end-to-end (reproduce -> root cause -> primitive -> fix) (L21.4/18.4)
