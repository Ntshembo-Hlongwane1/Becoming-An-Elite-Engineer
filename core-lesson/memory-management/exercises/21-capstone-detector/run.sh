#!/usr/bin/env bash
# Build & test the detector core (your HeapGuard), then DEMONSTRATE both deployment forms:
# (A) LD_PRELOAD onto a precompiled binary, (B) link-in via replacement operator new.
set -uo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$ROOT"; mkdir -p build

echo "──── (1) detector core: tests (your HeapGuard) ────"
g++ -std=c++20 -O1 -g -fsanitize=address,undefined -rdynamic -Iinclude -Itests tests/*.cpp -o build/tests 2>build/err || { cat build/err; exit 2; }
set +e; ./build/tests; code=$?; set -e

echo; echo "──── (2) DEPLOYMENT A — LD_PRELOAD onto an UNMODIFIED precompiled binary ────"
gcc -O0 -w preload/buggy.c -o build/buggy
gcc -O0 -fPIC -shared preload/detector.c -o build/detector.so
echo "  \$ LD_PRELOAD=./detector.so ./buggy   (binary was NOT rebuilt with the detector)"
LD_PRELOAD=./build/detector.so ./build/buggy 2>&1 | sed 's/^/  /' | head -3

echo; echo "──── (3) DEPLOYMENT B — link-in via replacement operator new (needs your HeapGuard) ────"
if [[ $code -eq 0 ]]; then
    g++ -std=c++20 -O0 -g -rdynamic -Iinclude src/buggy_target.cpp src/global_new.cpp -o build/linked 2>/dev/null
    echo "  \$ ./linked   (built WITH the detector linked in)"
    ./build/linked 2>&1 | sed 's/^/  /' | head -6
else
    echo "  (implement HeapGuard first — the link-in target uses it via operator new)"
fi

echo; echo "────────────────────────────────────────────"
if [[ $code -eq 0 ]]; then echo "ALL TESTS PASSED ✅  — detector core works; both deployment forms demonstrated above."
else echo "TESTS FAILED (or not implemented) ❌  — implement HeapGuard::allocate/deallocate."; fi
exit $code
