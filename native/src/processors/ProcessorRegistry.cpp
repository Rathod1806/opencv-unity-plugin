#include "ProcessorRegistry.h"
#include "features/EdgeProcessor.h"
#include "features/GrayscaleProcessor.h"
#include "features/ArUcoProcessor.h"
#include "features/FaceDetectorProcessor.h"
#include "../core/Logger.h"

int ProcessorRegistry::Create(const std::string& type)
{
    auto processor = CreateInstance(type);
    if (!processor) return -1;

    int handle = nextHandle_++;
    registry_[handle] = std::move(processor);
    CVLog(LogLevel::Info, "Created processor '" + type + "' handle=" + std::to_string(handle));
    return handle;
}

void ProcessorRegistry::Destroy(int handle)
{
    auto it = registry_.find(handle);
    if (it == registry_.end())
    {
        CVLog(LogLevel::Warning, "Destroy: invalid handle " + std::to_string(handle));
        return;
    }
    registry_.erase(it);
    CVLog(LogLevel::Info, "Destroyed processor handle=" + std::to_string(handle));
}

IProcessor* ProcessorRegistry::Get(int handle) const
{
    auto it = registry_.find(handle);
    return (it != registry_.end()) ? it->second.get() : nullptr;
}

void ProcessorRegistry::Clear()
{
    registry_.clear();
    CVLog(LogLevel::Info, "All processors cleared.");
}

std::unique_ptr<IProcessor> ProcessorRegistry::CreateInstance(const std::string& type) const
{
    if (type == "edge")      return std::make_unique<EdgeProcessor>();
    else if (type == "grayscale") return std::make_unique<GrayscaleProcessor>();
    else if (type == "aruco")     return std::make_unique<ArUcoProcessor>();
    else if (type == "face")      return std::make_unique<FaceDetectorProcessor>(1.1f, 2, 60);
    else
    {
        CVLog(LogLevel::Error, "Unknown processor type: " + type);
        return nullptr;
    }
}