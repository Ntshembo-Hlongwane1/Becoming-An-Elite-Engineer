# 19.3 — Use-after-free → type confusion

The second primitive. Where poisoning (§19.2) corrupts the *allocator*, this corrupts the *program's
model of its own objects*: two different types come to share one allocation, so writing one rewrites
the other. It's the dominant primitive in real UAF exploits (browsers, kernels).

## 1. The setup: reuse hands the same block to a new owner

Fast allocators reuse freed blocks eagerly (Lesson 7.3 tcache/fastbins; your pool's LIFO free list):
`free(p)` then `allocate()` of the same size class returns the **same address**. If you keep using the
freed pointer (a use-after-free, Lesson 12.5/8.5), you and the new owner alias the same bytes.

## 2. The attack: alias two types

```cpp
struct Session { bool is_admin; char name[24]; };   // type A: a privilege lives at offset 0
struct Blob    { uint64_t data[4]; };                // type B: attacker-controlled bytes, same size

Session* s = new (pool.allocate()) Session{false, "guest"};
pool.deallocate(s);                 // s is freed... but we keep the dangling pointer `s` (the UAF)
Blob* bl = new (pool.allocate()) Blob{};   // SAME block, now typed as a Blob
bl->data[0] = 0x0101010101010101;   // attacker writes Blob data...
// ...which overlaps Session::is_admin at offset 0:
assert(s->is_admin == true);        // the dangling Session now reads "admin"
```

The write through `bl` (a `Blob`) changed what `s` (a `Session`) sees, because they're the same bytes
interpreted two ways — **type confusion**. The attacker didn't need to know `is_admin`'s address or
overflow anything; they just had to control *when* the block is reused and *what* the new type writes
over the old type's sensitive field.

## 3. (measured) the privilege flips
```
session: is_admin=0 name=guest
after reuse, dangling session->is_admin = 1  (type confusion: privilege flipped!)
```
`(measured; uaf.cpp)` A `Session` that started as a non-admin guest reads back as **admin** after its
freed block was reused as a `Blob` whose first bytes are nonzero. If any code later checks
`s->is_admin`, the attacker has escalated privilege through a dangling pointer and a reuse they timed.

## 4. Why type confusion is so powerful

- **No overflow, no allocator corruption** — just a lifetime bug and reuse. It defeats a lot of
  overflow-focused hardening (canaries, bounds checks) because nothing is written out of bounds.
- **The overlap you get is free** — pick a "new type" whose attacker-controlled field lands on the old
  type's **function pointer / vtable / length / privilege flag**, and you have a tailored primitive. A
  `Blob` of raw bytes over a `Session`'s `is_admin` is the toy version; a controlled object over a
  C++ object's **vtable pointer** is how real UAFs reach code execution (the attacker's bytes become
  the vtable → virtual call jumps where they chose).
- **It's the #1 browser/kernel primitive** — most exploited-in-the-wild memory 0-days are UAFs
  (Lesson 16.5 data), and type confusion via reuse is how they're driven to control.

## 5. What stops it (preview of §19.4 and the earlier defenses)
- **Don't have the dangling pointer:** RAII / smart pointers (Lesson 12) make UAF unrepresentable for
  owned memory — the by-construction fix.
- **Quarantine / delayed reuse** (ASan Lesson 16.2; hardened allocators Lesson 17.4): don't hand the
  freed block back immediately, so the reuse window closes and a UAF faults instead of aliasing.
- **Poison on free** (Lesson 17.2): the freed block is wiped, so a dangling read sees poison (likely a
  crash) not stale-but-valid data.
- **Type-isolated heaps** (Lesson 17.4, `kalloc_type`/PartitionAlloc): a freed `Session`'s block can
  only be reused by another `Session`, never a `Blob` — removing cross-type confusion *by construction*.

## Drills
1. Reproduce `uaf.cpp`. Change `Blob` to overlap a *function pointer* in the old type instead of a
   bool; show the dangling call jumps to attacker bytes. What does this get you over flipping a flag?
2. Why do canaries and bounds checks (overflow defenses) NOT stop a type-confusion UAF? Which defenses
   in §5 do, and which is "by construction"?
3. Explain how quarantine (delayed reuse) converts this UAF from a silent type confusion into a
   detected crash (Lesson 16.2). What's the cost, and when does a UAF still escape quarantine?
4. A `unique_ptr<Session>` would have prevented this. State exactly which step becomes impossible and
   why (Lesson 12.5).

## My summary
