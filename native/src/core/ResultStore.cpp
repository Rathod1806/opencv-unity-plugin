#include "ResultStore.h"

// ---- ArUco -------------------------------------------------

void ResultStore::WriteArUco(int handle, const ArUcoResult& result)
{
    // Fast path: slot already exists (steady state — no lock)
    {
        auto it = arUco_.find(handle);
        if (it != arUco_.end())
        {
            it->second.Write(result);
            return;
        }
    }
    // Slow path: first write for this handle — insert under lock
    std::lock_guard<std::mutex> lock(insertMutex_);
    arUco_[handle].Write(result); // default-constructs slot then writes
}

ArUcoResult ResultStore::ReadArUco(int handle)
{
    auto it = arUco_.find(handle);
    if (it != arUco_.end())
        return it->second.Read();
    return {};
}

bool ResultStore::HasArUco(int handle) const
{
    auto it = arUco_.find(handle);
    return it != arUco_.end() && it->second.HasData();
}

// ---- Face --------------------------------------------------

void ResultStore::WriteFace(int handle, const FaceResult& result)
{
    {
        auto it = face_.find(handle);
        if (it != face_.end())
        {
            it->second.Write(result);
            return;
        }
    }
    std::lock_guard<std::mutex> lock(insertMutex_);
    face_[handle].Write(result);
}

FaceResult ResultStore::ReadFace(int handle)
{
    auto it = face_.find(handle);
    if (it != face_.end())
        return it->second.Read();
    return {};
}

bool ResultStore::HasFace(int handle) const
{
    auto it = face_.find(handle);
    return it != face_.end() && it->second.HasData();
}

// ---- Clear -------------------------------------------------

void ResultStore::ClearHandle(int handle)
{
    std::lock_guard<std::mutex> lock(insertMutex_);
    arUco_.erase(handle);
    face_.erase(handle);
}

void ResultStore::Clear()
{
    std::lock_guard<std::mutex> lock(insertMutex_);
    arUco_.clear();
    face_.clear();
}
