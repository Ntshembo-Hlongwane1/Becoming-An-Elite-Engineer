# Reverse-engineering writeup (fill this in)

Investigate `build/victim` (stripped) with objdump/gdb/readelf/nm. Record your findings.

## 1. Triage (Lesson 20.1)
- `file build/victim` / `readelf -h build/victim`:  EXEC or DYN (PIE)? ____
- `nm build/victim`:  symbols? ____
- `readelf -h build/victim_hard` + disasm: mitigations present (canary? PIE?) ____

## 2. Find the bug with no symbols (Lesson 20.4)
- `objdump -d -M intel build/victim | grep -B20 strcpy@plt`
- Which library import led you to the vulnerable function? ____
- The destination buffer: its offset from rbp = ____  ; its size (from the frame) = ____ bytes.
- Why is this a bug? (one line) ____

## 3. The frame (Lesson 20.2) — annotate greet's prologue/epilogue
- prologue instructions: ____
- buf is at [rbp - ____]; saved RBP at [rbp + ____]; saved return address at [rbp + ____].

## 4. Overflow offset (Lesson 20.3)
- Distance from buf to the saved return address = ____ bytes.
- Smallest input length that overwrites the saved return address = ____  (put this number in offset.txt)
- gdb confirmation: input of that length -> RIP = ____

## 5. Defense (Lesson 20.3 §4)
- On build/victim_hard the same input does what, and why? ____
- What would an attacker still need to exploit this if the canary/PIE/NX are on? (Lesson 19.5) ____
