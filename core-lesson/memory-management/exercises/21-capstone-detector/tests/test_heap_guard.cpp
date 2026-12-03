// Exercise 21 — the capstone detector core. Lesson 21.
#include <cstring>
#include "mm/heap_guard.hpp"
#include "minitest.hpp"
using namespace mm;

TEST(tracks_live_and_reports_leaks) {
    HeapGuard g;
    void* a = g.allocate(32); void* b = g.allocate(64);
    CHECK(a && b);
    CHECK_EQ(g.live(), std::size_t{2});
    CHECK_EQ(g.report_leaks(false), std::size_t{2});     // 2 outstanding = 2 leaks (with backtraces)
    g.deallocate(a); g.deallocate(b);
    CHECK_EQ(g.live(), std::size_t{0});
    CHECK_EQ(g.report_leaks(false), std::size_t{0});
}

TEST(detects_heap_overflow_via_canary) {
    HeapGuard g;
    auto* p = static_cast<unsigned char*>(g.allocate(16));
    std::memset(p, 'A', 17);                              // 1 byte past -> clobbers the trailing canary
    g.deallocate(p);                                      // canary check fires
    CHECK_EQ(g.overflow_detections(), std::size_t{1});
}

TEST(detects_double_free) {
    HeapGuard g;
    void* p = g.allocate(24);
    g.deallocate(p);
    g.deallocate(p);                                      // second free of the same pointer
    CHECK_EQ(g.double_free_detections(), std::size_t{1});
    CHECK_EQ(g.live(), std::size_t{0});
}

TEST(detects_invalid_free) {
    HeapGuard g;
    int stack_var = 0;
    g.deallocate(&stack_var);                             // never ours
    CHECK_EQ(g.invalid_free_detections(), std::size_t{1});
}

TEST(clean_usage_reports_nothing) {
    HeapGuard g;
    for (int i = 0; i < 100; ++i) { auto* p = static_cast<unsigned char*>(g.allocate(40)); std::memset(p, 0, 40); g.deallocate(p); }
    CHECK_EQ(g.overflow_detections(), std::size_t{0});
    CHECK_EQ(g.double_free_detections(), std::size_t{0});
    CHECK_EQ(g.invalid_free_detections(), std::size_t{0});
    CHECK_EQ(g.live(), std::size_t{0});
}
