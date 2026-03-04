#pragma once
#include <atomic>
#include <unordered_map>
#include <vector>
#include <cstdint>
#include <mutex>

struct ArUcoPose
{
    float rvec[3];
    float tvec[3];
    bool  valid;
};

struct ArUcoResult
{
    std::vector<int>                ids;
    std::vector<std::vector<float>> corners;
    std::vector<ArUcoPose>          poses;
    bool                            hasData = false;
};

struct FaceRect { float x, y, width, height; };

struct FaceResult
{
    std::vector<FaceRect> faces;
    bool                  hasData = false;
};

// ---- Lock-free double slot ---------------------------------

template<typename T>
struct DoubleSlot
{
    T                buffers[2];
    std::atomic<int> frontIndex{ 0 };  
    std::atomic<bool> dirty{ false };  
    
    void Write(const T& val)
    {
        int back       = 1 - frontIndex.load(std::memory_order_relaxed);
        buffers[back]  = val;
        frontIndex.store(back, std::memory_order_release);
        dirty.store(true, std::memory_order_release);
    }
    
    T Read()
    {
        dirty.store(false, std::memory_order_relaxed);
        return buffers[frontIndex.load(std::memory_order_acquire)];
    }

    bool HasData() const
    {
        if (!dirty.load(std::memory_order_acquire)) return false;
        return buffers[frontIndex.load(std::memory_order_acquire)].hasData;
    }
};

// ---- ResultStore -------------------------------------------

class ResultStore
{
public:
    void        WriteArUco(int handle, const ArUcoResult& result);
    ArUcoResult ReadArUco(int handle);
    bool        HasArUco(int handle) const;

    void       WriteFace(int handle, const FaceResult& result);
    FaceResult ReadFace(int handle);
    bool       HasFace(int handle) const;

    void ClearHandle(int handle);
    void Clear();

private:
    
    std::unordered_map<int, DoubleSlot<ArUcoResult>> arUco_;
    std::unordered_map<int, DoubleSlot<FaceResult>>  face_;

    mutable std::mutex insertMutex_;
};
