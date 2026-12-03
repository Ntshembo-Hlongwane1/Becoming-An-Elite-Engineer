# 21.1 — Architecture: four parts, one detector

The detector is not new ideas — it's the composition of four you've built. This file is the blueprint:
what each part contributes and how a single allocation flows through them.

## 1. The four parts (and their lessons)

| Part | What it does | From |
|---|---|---|
| **Interception** | see every `new`/`malloc` and `delete`/`free` | Lesson 8 (replace the allocator) |
| **Metadata** | per-block record: size, id, state, **allocation backtrace**, out of line | Lesson 16 (side table) |
| **Guarded storage** | canary around the payload; poison + quarantine/guard page on free | Lesson 17.2/17.4 |
| **Reporting** | on a violation or at exit, print the bug class + the backtrace(s) | Lesson 16.3 / 18.4 |

Each was an exercise; the capstone wires them together.

## 2. Data flow

**On `allocate(n)`:**
1. over-allocate: payload of `n` + a trailing **canary** word (Lesson 17.2);
2. write the canary just past the user bytes;
3. capture a short **backtrace** (`backtrace(3)`, Lesson 16.1) — *where this block was allocated*;
4. record `{ptr, size, id, state=LIVE, backtrace}` in the **out-of-line table** (Lesson 16);
5. return the user pointer.

**On `deallocate(p)`:**
1. look `p` up in the table:
   - absent → **invalid-free** (or **double-free** if it's marked freed) → report + return (Lesson 16.3);
2. check the trailing **canary** → changed ⇒ **heap overflow** → report with the allocation backtrace
   (Lesson 17.2);
3. **poison** the bytes (`0xDD`) so a later use-after-free reads garbage (Lesson 17.2); optionally
   **quarantine** (don't reuse) or `mprotect PROT_NONE` so UAF/overflow faults at the access (17.4);
4. mark the record freed (state magic) / remove it; record the **free backtrace** (for UAF reports).

**At exit:** every record still `LIVE` is a **leak** → report its size + allocation backtrace
(Lesson 16.3). (A whole-program version would add reachability, Lesson 16.3 §2; the exercise reports
outstanding blocks directly.)

## 3. The non-negotiable design rules (from the earlier lessons)
- **No recursion:** the detector's own storage is fixed/`mmap`-backed, never the allocator it hooks
  (Lesson 16.1 §3) — otherwise the first allocation loops forever.
- **Out-of-line metadata** (the table) so the program's overflow can't corrupt the detector's records
  (Lesson 16.1 §2); the inline canary is the one exception, placed deliberately to be overwritten.
- **Constant-initialised / ready before `main`** if you intercept globally (Lesson 8.4 §3).
- **Backtrace cost is paid once per allocation**, out of the hot path of the program under test — a
  debug tool, not production (Lesson 16.2 §3).

## 4. What it catches (preview of §21.3)
| Bug | Caught by | When |
|---|---|---|
| heap overflow | canary (and guard page) | at free (at the access, with a guard page) |
| use-after-free | poison + quarantine / guard page | at the access |
| double-free | state magic | at the second free |
| invalid-free | table lookup miss | at free |
| leak | live table at exit | at exit |

Five bug classes, four parts, all reused. The exercise builds the canary + table + state + leak path
(the deterministic, testable core); guard-page UAF is a measured demo + drill (it faults, hard to
unit-test in-process).

## Drills
1. Draw the allocate/free data flow (§2) as a diagram, labelling which lesson each step comes from.
   Which single step is the only *inline* metadata, and why does it have to be inline?
2. For each bug class in §4, name the part that catches it and the exact moment (free vs access vs
   exit). Which two need a guard page / quarantine rather than a canary, and why?
3. Why must the detector's table be fixed/`mmap`-backed (§3)? Trace the recursion if it used
   `std::vector` while intercepting global `operator new`.
4. ASan catches overflow at the *access* (shadow, Lesson 16.2); your canary catches it at *free*. Give
   a bug ASan catches that your canary-only detector misses, and the §21.3 feature that closes the gap.

## My summary
