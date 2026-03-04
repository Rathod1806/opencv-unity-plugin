#pragma once
#include <vector>
#include <atomic>
#include <cstdint>
#include <cstring>

class TripleBuffer
{
public:
    explicit TripleBuffer(size_t capacity);
    
    void Write(const uint8_t* data, size_t size);

    bool SwapToRead();

    const uint8_t* GetReadPointer() const;

    bool HasData() const { return hasData_.load(std::memory_order_acquire); }

    size_t Capacity() const { return capacity_; }

    void Resize(size_t newCapacity);

private:
    static constexpr int NUM_SLOTS = 3;

    std::vector<uint8_t> slots_[NUM_SLOTS];
    size_t               capacity_;
   
    std::atomic<uint8_t> state_{ 0b00'01'00 }; 
    int                  readSlot_{ 2 };       

    std::atomic<bool> hasData_{ false };

    // Decode state_ into components
    static int   WriteSlot(uint8_t s) { return (s >> 1) & 0x3; }
    static int   ReadySlot(uint8_t s) { return (s >> 3) & 0x3; }
    static bool  Dirty(uint8_t s)     { return (s & 0x1) != 0; }
    static uint8_t Encode(int w, int r, bool d)
    {
        return static_cast<uint8_t>((r << 3) | (w << 1) | (d ? 1 : 0));
    }
};
