# Decisions (one line each: decision — why — source)

## triage first: EXEC vs DYN(PIE), stripped?, mitigations — what each changes (20.1)

## bug fingerprint: strcpy@plt survives stripping -> leads to the vulnerable function (20.1/20.4)

## frame reading: buf at [rbp-0x10], saved RIP at [rbp+8]; offset = their distance (20.2/20.3)

## overflow offset recorded (and how you derived it from the frame, not guessed) (20.3)

## RIP = 0x41414141 => control-flow hijack confirmed in gdb (20.3 / Lesson 19)

## hardened build: canary (__stack_chk_fail, fs:0x28) aborts before ret; PIE randomizes (20.3 §4 / 17)

## honest ceiling: control proven; real RCE needs a target + ROP past NX + leak vs PIE (19.5 / 20.5)
