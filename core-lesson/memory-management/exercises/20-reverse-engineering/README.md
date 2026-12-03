# Exercise 20 — Reverse a stripped binary of your own code

Find the overflow offset by reading the binary, put it in `offset.txt`, and run `./run.sh` until it
prints `RIP CONTROL CONFIRMED`. Fill in `WRITEUP.md` as you go. Notes: `../../notes/20-reading-the-machine/`.

This is reverse engineering, not coding: you investigate a compiled program with `objdump`, `gdb`,
`readelf`, `nm` — no stub to fill, an analysis to perform and prove.

## What `run.sh` builds
- `build/victim_sym` — symbolized, `-O0`, non-PIE, no canary (read this to learn the mapping).
- `build/victim` — the same, **stripped** (no symbols) — your real target.
- `build/victim_hard` — hardened (stack canary + PIE) — the defense.

## Your task
1. **Triage** (Lesson 20.1): `file`/`readelf -h`/`nm` the stripped `build/victim` — EXEC or PIE? symbols?
2. **Find the bug with no symbols** (Lesson 20.4): `objdump -d -M intel build/victim | grep -B20 strcpy@plt`
   — the import fingerprint leads you to the vulnerable function even though its name is gone.
3. **Read the frame** (Lesson 20.2): find the destination buffer's offset (`[rbp-0x10]`) and the saved
   return address (`[rbp+8]`); the overflow offset is their distance.
4. **Record the offset** in `offset.txt` — the smallest input length that overwrites the saved return
   address. (Read the frame to derive it; the notes give the method, not the number — though §20.3 §3
   hints.)
5. **Confirm** — `./run.sh` feeds `offset` bytes under gdb and checks `RIP` becomes `0x41414141`
   (control-flow hijack), then shows the hardened build's canary aborting the same input.

## Success
`RIP CONTROL CONFIRMED at offset N ✅` (plus the canary defeating it on the hardened build). The stub
`offset.txt` is `0` → `NOT DONE`. Then complete `WRITEUP.md` (triage, bug, frame, offset, defense).

## Why this matters
You just found and proved a memory bug in a binary with **no source and no symbols** — the core RE
loop (Lesson 20.5), using only the structures you built in Lessons 5/7/19. Optional: load `build/victim`
in Ghidra/radare2 and compare its decompiler output to your hand analysis.

Run: `./run.sh`. Keep your findings in `WRITEUP.md`; fill `DECISIONS.md`.
