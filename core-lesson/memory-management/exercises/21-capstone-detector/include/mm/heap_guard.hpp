#pragma once
// Exercise 21 — the capstone heap-bug detector core. Notes: Lesson 21. Assembles Lesson 16 (metadata
// table + backtraces) + Lesson 17 (canary + poison + state magic). Backed by std::malloc so it never
// recurses when wired into a replacement global operator new (Lesson 8.4 / 16.1 §3).
//
// Per allocation: [user payload (n)][trailing canary]. Metadata (size/id/state/backtrace) lives in a
// fixed OUT-OF-LINE table keyed by the user pointer. On free: canary -> overflow; table -> double-/
// invalid-free; poison the bytes; record stays as FREED (double-free detection). report() lists leaks.
//
// YOU IMPLEMENT allocate() and deallocate(); the table, canary, backtrace capture, counters, and
// report are provided (your Lesson 16/17 work, wired up).
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <execinfo.h>
#include <mutex>

#include "mm/todo.hpp"

namespace mm {

class HeapGuard {
  public:
    static constexpr std::size_t kCap = 1u << 14;   // max simultaneously-tracked blocks
    static constexpr std::size_t kFrames = 8;        // backtrace frames per allocation
    static constexpr std::uint64_t kCanarySecret = 0x9E3779B97F4A7C15ull;
    enum State : std::uint8_t { EMPTY = 0, LIVE = 1, FREED = 2 };

    // ===== YOU IMPLEMENT (Lesson 21.1 §2) =====

    // Over-allocate n + 8 via std::malloc; write the canary at payload+n (canary_for(p)); capture a
    // backtrace; record {p,n,id,LIVE,bt} in the table; bump live/total; return the user pointer.
    void* allocate(std::size_t n) {
        std::lock_guard<std::mutex> lk(mu_);
        (void)n;
        Todo("HeapGuard::allocate");
    }

    // Free: nullptr -> no-op. Find p: FREED -> double-free (report+count,return); miss -> invalid-free
    // (report+count,return). LIVE: check canary_at(p) -> mismatch = overflow (report+count); poison
    // the n bytes (0xDD); mark the record FREED; --live; std::free(p).
    void deallocate(void* p) {
        std::lock_guard<std::mutex> lk(mu_);
        (void)p;
        Todo("HeapGuard::deallocate");
    }

    // ===== PROVIDED: counters, report, and the primitives your two methods use =====
    std::size_t live() const { std::lock_guard<std::mutex> lk(mu_); return live_; }
    std::size_t overflow_detections() const { std::lock_guard<std::mutex> lk(mu_); return overflow_; }
    std::size_t double_free_detections() const { std::lock_guard<std::mutex> lk(mu_); return double_; }
    std::size_t invalid_free_detections() const { std::lock_guard<std::mutex> lk(mu_); return invalid_; }

    // number of still-LIVE blocks (leaks); optionally print them with their allocation backtraces.
    std::size_t report_leaks(bool print = false) const {
        std::lock_guard<std::mutex> lk(mu_);
        std::size_t n = 0;
        for (std::size_t i = 0; i < kCap; ++i) if (t_[i].state == LIVE) {
            ++n;
            if (print) {
                std::fprintf(stderr, "[heapguard] LEAK: %zu bytes, id=%llu, allocated at:\n",
                             t_[i].size, (unsigned long long)t_[i].id);
                backtrace_symbols_fd(t_[i].bt, (int)t_[i].nframes, 2);
            }
        }
        return n;
    }

    struct Rec { void* key; std::size_t size; std::uint64_t id; void* bt[kFrames]; int nframes; State state; };

    // canary value for a block at user pointer p (per-block, secret-derived — Lesson 17.2)
    static std::uint64_t canary_for(const void* p) {
        return kCanarySecret ^ (reinterpret_cast<std::uintptr_t>(p) * 0x100000001B3ull);
    }
    std::uint64_t& canary_at(void* p, std::size_t n) { return *reinterpret_cast<std::uint64_t*>(static_cast<char*>(p) + n); }

    std::size_t slot_for_insert(void* p) const { std::size_t i = h(p); for (std::size_t k=0;k<kCap;++k,i=(i+1)&(kCap-1)) if (t_[i].state!=LIVE) return i; return kNpos; }
    std::size_t find(void* p) const { std::size_t i = h(p); for (std::size_t k=0;k<kCap;++k,i=(i+1)&(kCap-1)) { if (t_[i].state==EMPTY) return kNpos; if (t_[i].key==p && t_[i].state!=EMPTY) return i; } return kNpos; }
    static constexpr std::size_t kNpos = ~std::size_t{0};
    static std::size_t h(const void* p){ std::uint64_t x=reinterpret_cast<std::uintptr_t>(p)>>4; x*=0x9E3779B97F4A7C15ull; return (std::size_t)x & (kCap-1); }
    static int capture_bt(void** bt){ return backtrace(bt, (int)kFrames); }

    // data (used by your allocate/deallocate)
    mutable std::mutex mu_;
    Rec t_[kCap]{};
    std::size_t live_ = 0, total_ = 0, overflow_ = 0, double_ = 0, invalid_ = 0;
    std::uint64_t next_id_ = 1;
};

}  // namespace mm
