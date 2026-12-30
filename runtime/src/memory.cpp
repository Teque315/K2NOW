#include <kz/memory.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#include <unistd.h>
#endif

GuestMemory::~GuestMemory() { release(); }

bool GuestMemory::reserve(size_t bytes) {
    if (base_) return true;
#ifdef _WIN32
    void* p = VirtualAlloc(nullptr, bytes, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!p) return false;
#else
    void* p = mmap(nullptr, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED) return false;
#endif
    base_ = static_cast<u8*>(p);
    size_ = bytes;
    return true;
}

void GuestMemory::release() {
    if (!base_) return;
#ifdef _WIN32
    VirtualFree(base_, 0, MEM_RELEASE);
#else
    munmap(base_, size_);
#endif
    base_ = nullptr;
    size_ = 0;
}
