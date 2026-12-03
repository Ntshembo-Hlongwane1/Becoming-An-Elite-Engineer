/* Deployment form 2 (LD_PRELOAD): mmap-backed malloc/free override (no dlsym recursion, Lesson 21.2).
   Drop onto any dynamically-linked binary: LD_PRELOAD=./detector.so ./target */
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
struct Hdr { size_t size; uint64_t canary; };
static const uint64_t MAGIC = 0xDEADC0DEBEEF1234ull;
static long PG;
void* malloc(size_t n) {
    if (!PG) PG = sysconf(_SC_PAGESIZE);
    size_t total = sizeof(struct Hdr) + n + sizeof(uint64_t);
    size_t rounded = (total + PG - 1) & ~(size_t)(PG - 1);
    void* base = mmap(0, rounded, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (base == MAP_FAILED) return 0;
    struct Hdr* h = (struct Hdr*)base; h->size = n; h->canary = MAGIC;
    char* user = (char*)base + sizeof(struct Hdr);
    *(uint64_t*)(user + n) = MAGIC;                 /* trailing canary */
    return user;
}
void free(void* p) {
    if (!p) return;
    struct Hdr* h = (struct Hdr*)((char*)p - sizeof(struct Hdr));
    if (h->canary != MAGIC) { fprintf(stderr, "[detector] invalid/double free %p\n", p); return; }
    if (*(uint64_t*)((char*)p + h->size) != MAGIC)
        fprintf(stderr, "[detector] HEAP BUFFER OVERFLOW on free: %zu-byte block overflowed\n", h->size);
    h->canary = 0;
    size_t total = sizeof(struct Hdr) + h->size + sizeof(uint64_t);
    munmap(h, (total + PG - 1) & ~(size_t)(PG - 1));
}
void* calloc(size_t a, size_t b) { size_t n = a * b; void* p = malloc(n); if (p) memset(p, 0, n); return p; }
