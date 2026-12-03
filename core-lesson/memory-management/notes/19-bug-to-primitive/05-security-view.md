# 19.5 — The Security Researcher's View: the honest ceiling and the discipline

This lesson *is* offense, so the security view is the meta-skill: how a researcher **assesses** a bug
(not overstates it), the **discipline** of building primitives you understand and can defend, and the
ethics that keep this work legitimate. You've now stood on both sides of the heap — this is how a pro
reasons about it.

## 1. Assess, don't overclaim — the ceiling in practice
You built an **arbitrary write** against your pool. A wannabe says "I have RCE." A researcher says
exactly what's true and what's missing:
- **What you have:** write-what-where via free-list poisoning (§19.2), reusable, deterministic *in this
  lab*.
- **What a real target adds:** you aimed at a global whose address you *knew*. Against ASLR (Lesson
  17.4) you'd first need an **info leak / arbitrary read** to learn a heap or target address; you'd
  need **grooming** to get the chunks adjacent and on the right list; and to reach **code execution**
  you'd pick a target (function pointer / vtable / return address) and get past **NX** (ROP) and maybe
  **CFI / pointer auth**.
- **So the honest report is:** "heap overflow → free-list poisoning → arbitrary write; to reach RCE
  still needs (a) a heap-address leak to defeat ASLR/safe-linking, (b) a control target, (c) a
  code-reuse chain past NX." That sentence is the professional deliverable (and the §18.4 writeup's
  impact section).

## 2. Why building it beats reading about it
Running a how2heap script teaches you the *steps*; building the primitive on your own allocator teaches
you the *invariants it violates* — which is what lets you (a) find the next bug, because you know what
a healthy free list looks like and what a corrupted one looks like; (b) recognize a target's allocator
and reason about which primitives survive its hardening (Lesson 20 RE); and (c) design defenses that
actually cut the rung (§19.4), not cargo-culted mitigations. The elite difference is understanding the
mechanism well enough to *defend* it — which is why every attack here ends with the defense.

## 3. Offense ⇄ defense are the same knowledge
Each primitive maps to a defense and vice-versa (§19.4 table). The researcher who can poison a free
list is exactly the one who knows safe-linking is the fix and why a leak defeats it; the one who builds
type confusion is the one who argues for type-isolated heaps. In a blue-team/defender role this is how
you prioritize mitigations by the rung they cut; in a red-team/research role it's how you pick the bug
whose primitive survives the target's defenses. Same map, read in two directions.

## 4. Ethics and scope — the line that keeps this work legitimate
Everything here is your own code, one process, no boundary crossed, and every attack is paired with its
defense — the educational/defensive context this belongs in. The same techniques against systems you
don't own or lack written authorization to test cross into illegality and harm; "it was just a PoC" is
not a defense when the PoC works on the real thing. The professional norms: operate only on targets you
own or are **authorized** (engagement scope, bug bounty terms, a CTF); **disclose responsibly** (report
to the owner, give time to fix) rather than drop or sell; and keep weaponized exploits for authorized
use. The skill is dual-use; your **intent, authorization, and disclosure** are what make it security
engineering rather than crime. This matters more, not less, as you get good at it.

## 5. Through-line to the rest of Phase F
- **Lesson 20 (RE):** you'll read the *binary* of a vulnerable program and find the bug without source
  — the step before you could even start building a primitive against a real target.
- **Lesson 21 (capstone):** the detector that catches these attacks (interception + metadata + the
  §19.4 defenses) in CI/lab — the defensive product of this knowledge.
- Your **media-stack** parsers are the realistic attack surface: fuzz them (18), assess any bug up this
  ladder (19), and harden the allocators behind them (17) — the whole loop on your own system.

## My summary
