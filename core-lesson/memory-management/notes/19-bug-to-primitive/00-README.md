# Lesson 19 — From Bug to Primitive: Controlled Exploitation (Phase F)

> Status: complete. Exercise: `../../exercises/19-exploitation/`.
>
> Lesson 18 *found* a bug. This lesson answers the question that separates "I found a crash" from "I
> understand the vulnerability": **what can an attacker actually do with it?** You turn a heap overflow
> in *your own* allocator into a **free-list poisoning** primitive — making `malloc` hand back an
> address *you* chose — and then into an **arbitrary write**; and you turn a use-after-free into a
> **type confusion** that flips a privilege flag. Then you point the *same* exploit at your Lesson-17
> **hardened** allocator and watch each step die. This is the "elite, not wannabe" core: you don't run
> someone's CTF script — you build the primitive on code you wrote, understand every byte, and prove
> the defense. Strictly a **local lab, your own code, defensive intent** — exactly the authorized,
> educational context this kind of work belongs in.

This is Phase F, Lesson 2. It is the payoff of Lesson 7 (free-list allocator), 7.5 (the attacks named),
10.5 (why ASan is blind inside an arena), and 17 (the hardening). It assumes no prior exploitation
experience.

## Scope & ethics (read once)
Everything here runs **in one process, on allocators you built, against a global you control** — no
network, no third-party software, no privilege boundary crossed. The goal is to *understand and
defeat* the primitive, which is why the lesson ends every attack with the hardening that stops it.
This is the standard way memory-safety is taught and researched; applying these techniques to systems
you don't own or aren't authorized to test is a different thing entirely, and not what this is.

## Ground rules recap
Every claim is quoted or marked **(measured)** (run on your VM — GCC 15.2.0 + ASan). New sources at
the bottom; most are reused from Lessons 7/17.

## Read in order
1. `01-the-primitive-ladder.md` — the vocabulary: bug → corruption → *primitive* (relative/arbitrary
   write, arbitrary read, control-flow) → impact; why "crash" is step one, not the finish.
2. `02-free-list-poisoning.md` — the headline: a heap overflow rewrites a freed chunk's free-list
   `next`, so the next `malloc` returns an attacker-chosen address → arbitrary write. Measured on your
   vuln pool: `g_target` overwritten with `0xC0FFEE`; ASan sees nothing (Lesson 10.5).
3. `03-use-after-free-and-type-confusion.md` — a dangling pointer + reuse of the block as a different
   type → **type confusion**. Measured: a freed `Session`'s `is_admin` flips to true after the block
   is reused as a `Blob`.
4. `04-hardening-defeats-it.md` — the same exploit against the Lesson-17 hardened pool: **safe-linking**
   masks the poisoned pointer (decode → garbage → rejected) and the **canary** catches the overflow.
   Measured: exploit `DEFEATED`, corruption detected. What each defense removes.
5. `05-security-view.md` — the honest ceiling: what these primitives give, what still gates RCE
   (ASLR, leaks, CFI), and the researcher's build→break→defend discipline.
6. `06-glossary.md`.

Then do the exercise: **write the free-list poisoning exploit** (templated over an allocator) so it
achieves an arbitrary write against your **vulnerable** pool, and confirm the **identical** exploit is
**defeated** by your **hardened** pool. You implement the attack; the test asserts both outcomes.

## The one-paragraph picture
A memory bug is not an exploit — it's raw material. The attacker's job is to refine it up a **ladder**:
a heap overflow (Lesson 7.5) first becomes **metadata corruption** (overwrite a chunk header or a
free-list pointer), which becomes a **primitive** — a repeatable capability like "write a chosen value
to a chosen address." The cleanest example is **free-list poisoning**: free a chunk (its payload now
holds the allocator's `next` pointer), overflow an adjacent live chunk to overwrite that `next` with a
target address, then allocate twice — the second allocation returns your **target**, and writing to
that "allocation" is an **arbitrary write** (you can flip an auth flag, overwrite a function pointer,
etc.). A **use-after-free** gives a related primitive: keep using a freed pointer while the allocator
hands the same block to a different object, and the two *types* now alias the same bytes — write one,
corrupt the other (**type confusion**). None of this trips AddressSanitizer when the allocator is your
own arena (Lesson 10.5), which is exactly why the allocator must defend *itself*: **safe-linking**
(Lesson 17.3) turns the poisoned `next` into garbage the allocator rejects, and a **canary** (Lesson
17.2) catches the overflow that corrupted it. You build the attack and watch the defense end it.

## New / reused sources (also in `SOURCES.md`)
| Key | Source |
|---|---|
| `[SAFELINK]` | glibc 2.32 Safe-Linking (reused, Lesson 17). https://sourceware.org/git/?p=glibc.git;a=commit;h=a1a486d70ebcc47a686ff5846875eacad0940e41 |
| `[MCCP §12]` / `[MEM §1.x]` | ABA / heap overflow framing (reused). |
| `[HPC §4]` | Alheraki, *The Hidden Power: C++26 in Offensive & Defensive Cybersecurity* — heap exploitation primitives, defensively. |
| `[PHRACK-malloc]` | Phrack, *Once upon a free()* / *Vudo malloc tricks* — the classic free-list/unlink technique (studied as mechanism, not reproduced as a weaponized chain). http://phrack.org/issues/57/9.html |
| `[SHELLPHISH-how2heap]` | shellphish, *how2heap* — a catalogue of heap techniques (reference for the named attacks). https://github.com/shellphish/how2heap |
