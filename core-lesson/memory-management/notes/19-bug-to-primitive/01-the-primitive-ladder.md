# 19.1 — The primitive ladder

The single most important mental model in exploitation: a bug is not an exploit. You *climb* from a
bug to impact through intermediate **primitives**, and each rung is where a defense can cut the chain.
Knowing the ladder is what lets you assess "how bad is this bug?" honestly (the ceiling discipline
from every security view).

## 1. The rungs

```
  bug  →  memory corruption  →  primitive  →  impact
```

- **Bug** — the raw flaw: a heap overflow, a use-after-free, a double-free (Lessons 7.5/8.5/13.5). On
  its own it may just crash.
- **Memory corruption** — you've used the bug to change memory you shouldn't: an adjacent object's
  field, a chunk header's size, a free-list `next` pointer. Still not control — just "I changed bytes."
- **Primitive** — a *repeatable, parameterised capability*. The ladder's key rungs:
  - **relative write** — write near a known object (overflow into the next field);
  - **arbitrary write ("write-what-where")** — write a *chosen value* to a *chosen address* (the big
    one; free-list poisoning gives this, §19.2);
  - **arbitrary read** — read a chosen address (leaks secrets/pointers → defeats ASLR);
  - **type confusion** — make two types alias one allocation (§19.3);
  - **control-flow hijack** — overwrite a return address / function pointer / vtable → execute chosen
    code.
- **Impact** — what the primitive buys: flip an auth flag, leak a key, get code execution (RCE),
  escalate privilege.

## 2. Why "primitive" is the word that matters

A primitive is valuable because it's **reusable and composable**. "I overflowed and it crashed" is a
dead end; "I have an arbitrary write" is a *tool* you point at whatever target achieves impact —
an auth boolean, a `__free_hook`/function pointer, a saved return address, a vtable. Exploit
development is mostly *building primitives* and then *choosing targets* for them. The exercise builds
one primitive (arbitrary write via poisoning) and aims it at one target (a global flag) — the same
shape as a real exploit, minus the target-hunting.

## 3. The two bugs you'll climb from

- **Heap overflow → free-list poisoning → arbitrary write** (§19.2). The overflow corrupts a freed
  chunk's `next`; the allocator then *hands you* the target address as a normal allocation. This is
  the fastbin/tcache-poisoning family (Lesson 7.5), here on your own pool.
- **Use-after-free → type confusion** (§19.3). The freed block is reused as a different type while you
  still hold the old pointer; writing through one view corrupts the other.

Both reach the "primitive" rung from an ordinary bug, and both are invisible to ASan inside a custom
arena (Lesson 10.5) — which is why §19.4's allocator hardening is the defense, not the sanitizer.

## 4. The honest ceiling (why you stop and assess)

Each rung has obstacles (the modern mitigations, Lesson 17.4):
- an **arbitrary write** still needs a *useful target* whose address you know — and **ASLR**
  randomizes addresses, so you often need an **arbitrary read / info leak** first;
- **control-flow hijack** must get past **NX** (→ ROP) and maybe **CFI / pointer auth**;
- **safe-linking** (§19.4) can block the poisoning step outright.

So a researcher reports a bug as *"gives primitive X; to reach impact Y still needs Z (a leak, a
target, a second bug)."* That sentence — not "it crashed" — is the deliverable. You'll write it for
the exercise's bug in the §19.5 drill.

## Drills
1. For each rung in §1, name a concrete target you'd aim an **arbitrary write** at to get (a) privilege
   escalation, (b) code execution. Why does each achieve impact?
2. Why is "arbitrary write" more valuable than "I overflowed a 16-byte buffer by 4 bytes" even though
   both are the same bug? Frame it in terms of reusable primitives (§2).
3. Given an arbitrary **read** primitive and ASLR, explain the two-step chain to a reliable arbitrary
   **write** at a useful target. Which mitigation forces the read step?
4. Write the one-sentence honest-ceiling assessment (§4) for "a heap overflow into my free-list pool
   that poisons `next`" — primitive, obstacles, what's still needed for RCE.

## My summary
