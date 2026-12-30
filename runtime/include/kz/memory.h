#pragma once
#include <kz/base.h>
#include <cstddef>

// 4 GB guest memory reservation. Guest addresses are offsets from base().
// Contents stay big-endian (as on the PS3). The reservation is shared by
// the game module and the runtime, so atomics/reservations see one view.
class GuestMemory {
public:
    GuestMemory() = default;
    ~GuestMemory();
    GuestMemory(const GuestMemory&) = delete;
    GuestMemory& operator=(const GuestMemory&) = delete;

    bool reserve(size_t bytes = kGuestMemoryBytes);
    void release();
    u8* base() const { return base_; }
    size_t size() const { return size_; }
    bool contains(u32 addr, size_t len = 1) const { return (u64)addr + len <= size_; }

private:
    u8* base_ = nullptr;
    size_t size_ = 0;
};
