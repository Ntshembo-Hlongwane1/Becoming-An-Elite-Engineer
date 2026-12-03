// Deployment form 1 (link-in): a replacement global operator new/delete backed by HeapGuard.
// Link this into a target and every new/delete is checked. Reports leaks at exit.
#include "mm/heap_guard.hpp"
#include <new>
static constinit mm::HeapGuard g_guard{};
mm::HeapGuard& detector() { return g_guard; }
void* operator new(std::size_t n) { void* p = g_guard.allocate(n); if (!p) throw std::bad_alloc{}; return p; }
void* operator new[](std::size_t n) { return ::operator new(n); }
void operator delete(void* p) noexcept { g_guard.deallocate(p); }
void operator delete(void* p, std::size_t) noexcept { g_guard.deallocate(p); }
void operator delete[](void* p) noexcept { g_guard.deallocate(p); }
void operator delete[](void* p, std::size_t) noexcept { g_guard.deallocate(p); }
namespace { struct AtExit { ~AtExit() { g_guard.report_leaks(true); } } g_atexit; }
