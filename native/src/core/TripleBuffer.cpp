#include "TripleBuffer.h"
#include <cassert>

TripleBuffer::TripleBuffer(size_t capacity) : capacity_(capacity)
{
    for (auto& slot : slots_)
        slot.resize(capacity);
    
    state_.store(Encode(0, 1, false), std::memory_order_relaxed);
    readSlot_ = 2;
}

void TripleBuffer::Resize(size_t newCapacity)
{
    capacity_ = newCapacity;
    for (auto& slot : slots_)
        slot.resize(newCapacity);
    hasData_.store(false, std::memory_order_release);
}

void TripleBuffer::Write(const uint8_t* data, size_t size)
{
    uint8_t s = state_.load(std::memory_order_relaxed);
    int w = WriteSlot(s);

    std::memcpy(slots_[w].data(), data, size < capacity_ ? size : capacity_);

    uint8_t desired;
    do {
        s = state_.load(std::memory_order_relaxed);
        w = WriteSlot(s);
        int r = ReadySlot(s);
        // Swap write and ready slots, set dirty flag
        desired = Encode(r, w, true);
    } while (!state_.compare_exchange_weak(s, desired,
                                           std::memory_order_release,
                                           std::memory_order_relaxed));

    hasData_.store(true, std::memory_order_release);
}

bool TripleBuffer::SwapToRead()
{
    uint8_t s = state_.load(std::memory_order_relaxed);

    if (!Dirty(s)) return false;
    
    uint8_t desired;
    do {
        s = state_.load(std::memory_order_relaxed);
        if (!Dirty(s)) return false;
        int ready = ReadySlot(s);
        int w     = WriteSlot(s);
        
        desired = Encode(w, readSlot_, false);
        if (state_.compare_exchange_weak(s, desired,
                                         std::memory_order_acquire,
                                         std::memory_order_relaxed))
        {
            readSlot_ = ready;
            return true;
        }
    } while (true);
}

const uint8_t* TripleBuffer::GetReadPointer() const
{
    return slots_[readSlot_].data();
}
