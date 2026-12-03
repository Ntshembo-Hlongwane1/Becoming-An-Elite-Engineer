# 19.2 — Free-list poisoning → arbitrary write

This is the headline primitive, and you'll build it. It turns a heap overflow into "`malloc` returns
an address I chose," which is one dereference away from an arbitrary write. It's the fastbin/tcache
poisoning of Lesson 7.5, on your own pool.

## 1. The setup: a free block *is* a free-list node

Recall Lesson 7.2 §2 / 10.3: a free chunk's payload holds the allocator's intrusive free-list `next`
pointer. In the vulnerable pool (contiguous fixed blocks, raw `next`):

```cpp
void* allocate()        { void* b = head; head = *(void**)b; return b; }   // pop: head = b->next
void  deallocate(void* p){ *(void**)p = head; head = p; }                  // push: p->next = head
```

So after `deallocate(b)`, the first 8 bytes of `b` are the free-list `next`. Whoever controls those 8
bytes controls what `allocate()` returns after `b` is popped. That is the attack surface.

## 2. The exploit, step by step

Two blocks `a` and `b` are allocated adjacently (block *i* lives at `base + i*block_size`), then `b` is
freed. An overflow of `a` reaches into `b`:

```cpp
void* a = pool.allocate();          // block 0
void* b = pool.allocate();          // block 1 (adjacent: b == (char*)a + block_size)
pool.deallocate(b);                 // b -> free list; now *(void**)b == old head

// --- the heap overflow: write past a's payload into b's free-list `next` ---
void** b_next = (void**)((char*)a + pool.block_size());   // this points at b (== &b->next)
*b_next = &g_target;                // POISON: redirect b's next to the address we want

void* x = pool.allocate();          // pops b   (head now = our poisoned &g_target)
void* y = pool.allocate();          // pops &g_target  <-- malloc returned an address WE chose
*(uint64_t*)y = 0xC0FFEE;           // ARBITRARY WRITE to g_target
```

The crucial move is `*b_next = &g_target`: a single out-of-bounds write (the bug) edits the allocator's
*control data*, and two allocations later the allocator itself hands you the target. You never wrote to
`g_target` directly — the allocator did it for you, which is why it bypasses any bounds-checking on
`g_target`'s own code path.

## 3. (measured) it works, and ASan doesn't see it

On your VM, against the vulnerable pool:
```
y == &g_target : YES
g_target = 0xc0ffee  (arbitrary write ACHIEVED)
```
`(measured; the exercise)` — `g_target` (a global the attacker "shouldn't" control) was set to
`0xC0FFEE` through a pool allocation. And note what's **absent**: no AddressSanitizer error. The
overflow from `a` into `b` stays **inside the pool's one backing allocation**, so ASan considers it
in-bounds (Lesson 10.5). The bug is real, exploitable, and invisible to the tool you'd normally trust
— the entire argument for the allocator defending itself (§19.4).

## 4. Why this generalizes (the real-world shape)

The exercise aims the write at a global `g_target` whose address it knows, to keep it deterministic.
Real exploitation differs only in the two things §19.1 §4 flagged:
- **the target** is something impactful — a function pointer, `__free_hook`/`__malloc_hook` (historic
  glibc), a vtable, a saved return address, an auth field in a live object; and
- **knowing its address** usually needs an info leak first (ASLR), and **grooming** to get `a` and `b`
  adjacent and `b` on the right free list.
The *primitive* — "poison a free-list pointer, get an arbitrary allocation" — is identical. This is the
technique behind a large fraction of historic heap exploits; the named variants (fastbin dup, tcache
poisoning, House of Spirit/Force, unlink) are elaborations for different allocator states
(`[PHRACK-malloc]`, `[SHELLPHISH-how2heap]`), all studied as *mechanism* here.

## Drills
1. Implement the §2 exploit against the exercise's `VulnPool` and confirm the measured result. Which
   single line is the bug (the OOB write), and which line is where the allocator "does the write for
   you"?
2. Change the target from `g_target` to a function pointer `void(*fp)()` and make the poisoned
   allocation overwrite it with the address of a `win()` function. What extra step (vs the global
   flag) does a real attacker need that you skipped here? (§4 — the address.)
3. Why does the overflow need `a` and `b` to be *adjacent*, and how does the attacker arrange that in
   practice (heap grooming)? What does `block_size()` give you that a real attacker must reverse-engineer?
4. Explain precisely why ASan reports nothing for the §2 overflow but *would* report it if `a` were a
   separate `malloc` allocation instead of a pool block (Lesson 10.5 / 16.2).

## My summary
