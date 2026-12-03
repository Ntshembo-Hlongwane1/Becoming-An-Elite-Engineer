# 19.4 — The same exploit, defeated by hardening

The payoff of the whole security track: take the working free-list poisoning exploit (§19.2) and run
it, **unchanged**, against your Lesson-17 hardened pool. Each hardening feature cuts a specific rung of
the ladder. This is build→break→**defend** closed on your own code.

## 1. Safe-linking turns the poison into garbage

The vulnerable pool stores the free-list `next` **raw**, so the attacker writes `&g_target` and it's
used verbatim (§19.2). The hardened pool stores it **safe-linked** (Lesson 17.3): `next ⊕ (slot >>
12)`, and on `allocate` it decodes and **range-checks** the result:

```cpp
void* allocate() {
    if (!head) return nullptr;
    void* b   = head;
    void* nxt = dec(*(uintptr_t*)b, b);          // decode: stored ⊕ (b >> 12)
    if (nxt && !in_range(nxt)) { ++corrupt; head = nullptr; return nullptr; }  // reject forged link
    head = nxt; return b;
}
```

Now the attacker writes the **raw** `&g_target` into `b`'s slot (they don't know the per-run secret
`b >> 12`). When `allocate` decodes it, it computes `&g_target ⊕ (b >> 12)` = **garbage**, which fails
`in_range` → the allocator refuses to hand it out and flags corruption. To make the decode yield
`&g_target`, the attacker would have to write `&g_target ⊕ (b >> 12)` — i.e. **already know the
secret**, which needs an info leak (§19.5). The single XOR moved the bug from "one overflow → arbitrary
write" to "needs a heap-address leak first."

## 2. (measured) the exploit dies

Same exploit code, hardened pool, on your VM:
```
y == &g_target : no ; corruption_detected=1
g_target = 0x0  (exploit DEFEATED)
```
`(measured; the exercise)` The poisoned allocation returned `nullptr` instead of `&g_target`, the
allocator counted the corruption, and `g_target` was never touched. The arbitrary write is gone.

## 3. The canary catches the overflow itself

Safe-linking defeats the *use* of the corrupted pointer; a **canary** (Lesson 17.2) catches the
*corruption* at its source. With a per-block secret canary around each payload, the overflow from `a`
that reached `b` also crossed `a`'s trailer canary → the next operation on `a` detects the mismatch and
aborts. So even an attacker who somehow forged a valid safe-linked pointer is caught by the canary
having been trampled on the way. Two independent defenses on the same bug = defense in depth (Lesson
17.4 §4): the attacker must defeat *both*.

## 4. And the type-confusion UAF (§19.3)

Different bug, different defenses, same idea of cutting a rung:
- **Quarantine / delayed reuse** (Lesson 17.4): the freed `Session` block isn't handed back
  immediately, so the `Blob` lands elsewhere — no aliasing; and the dangling `Session` read hits
  poisoned memory → fault, not a silent flip.
- **Type isolation** (Lesson 17.4): a `Session` block can only become another `Session` → a `Blob` can
  never overlap it → confusion impossible *by construction*.
- **RAII** (Lesson 12): no dangling pointer exists to begin with — the by-construction language fix.

## 5. The lesson: the allocator is the control point

ASan couldn't see either attack (Lesson 10.5), so the defense lives **in the allocator**, not in a
sanitizer bolted on top. Every hardening feature maps to a rung:
| Attack step | Defense that cuts it |
|---|---|
| overflow corrupts metadata | **canary** detects it (17.2) |
| corrupted `next` used as a pointer | **safe-linking** + range check reject it (17.3) |
| freed block reused as another type | **quarantine** + **type isolation** prevent it (17.4) |
| any linear overflow reaching a guard | **guard page** faults (17.4) |
| double-free re-links a chunk | **freed-magic** detects it (17.2) |

You built the attacks *and* the allocator that stops them. That full loop — and the ability to say
exactly which defense stops which rung — is the researcher capability this curriculum was for.

## Drills
1. Run the exercise's exploit against both pools and confirm `ACHIEVED` vs `DEFEATED`. Then remove
   safe-linking from the hardened pool (make `enc`/`dec` identity) and show the exploit succeeds again
   — proving safe-linking is the specific defense.
2. The exercise defeats poisoning with safe-linking. Add a canary and show it *also* catches the
   overflow independently (defense in depth, §3). Which fires first?
3. For the UAF (§19.3), implement quarantine (don't reuse a freed block for N frees) and show the type
   confusion no longer happens. What's the memory cost, and when does the UAF still win?
4. Fill in §5's table for a *double-free* attack on your pool: which defense cuts it, and at which step?

## My summary
