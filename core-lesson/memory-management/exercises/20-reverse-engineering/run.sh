#!/usr/bin/env bash
# Build the victim (symbolized, stripped, hardened), demonstrate the RE workflow, and CHECK the
# overflow offset you recorded in offset.txt reproduces RIP control. Needs: gcc, objdump, readelf, nm, gdb, python3.
set -uo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$ROOT"; mkdir -p build
for t in gcc objdump readelf nm gdb python3; do command -v "$t" >/dev/null || { echo "missing tool: $t"; exit 2; }; done

echo "── building ──"
gcc -O0 -g -fno-stack-protector -fcf-protection=none -no-pie src/victim.c -o build/victim_sym || exit 2
cp build/victim_sym build/victim && strip -s build/victim
gcc -O0 -g -fstack-protector-all -fpie -pie src/victim.c -o build/victim_hard || exit 2

echo "── triage: readelf type + stripped symbols ──"
readelf -h build/victim | grep -E 'Type:'
echo -n "nm build/victim: "; nm build/victim 2>&1 | head -1
echo "── bug fingerprint in the STRIPPED binary (strcpy@plt still visible) ──"
objdump -d -M intel build/victim | grep -E 'call.*strcpy@plt' | head -1 || true

echo "── your recorded overflow offset ──"
OFF="$(tr -dc '0-9' < offset.txt)"; echo "offset.txt = ${OFF:-<empty>}"
if [[ -z "${OFF:-}" || "$OFF" -lt 1 ]]; then echo "NOT DONE ❌  — find the offset to the saved return address (Lesson 20.2–20.4) and put it in offset.txt"; exit 1; fi

PAY="$(python3 -c "print('A'*$OFF)")"
RIP="$(gdb -q -batch -nx -ex run -ex 'printf "%x\n", (unsigned long)$pc & 0xffffffff' --args build/victim "$PAY" 2>/dev/null | grep -oE '^[0-9a-f]+$' | tail -1)"
echo "── gdb: input of $OFF 'A' -> RIP low32 = 0x${RIP:-?} ──"
echo "── hardened build, same input ──"
HARD="$(./build/victim_hard "$PAY" 2>&1 | tail -1)"; echo "  $HARD"
echo "──────────────────────────────────────"
if [[ "${RIP:-}" == "41414141" ]]; then
    echo "RIP CONTROL CONFIRMED at offset $OFF ✅  — the saved return address is now your bytes (0x41414141)."
    echo "$HARD" | grep -qi 'stack smashing' && echo "and the hardened build's canary ABORTED the same overflow ✅ (defense confirmed)."
    exit 0
else
    echo "offset $OFF did not yield clean RIP control (got 0x${RIP:-?}). Re-read the frame: buf is at [rbp-0x10],"
    echo "saved return address at [rbp+8] — the offset is their distance. (Hint: it's 24 to reach it, 28 for 4 bytes.)"
    exit 1
fi
