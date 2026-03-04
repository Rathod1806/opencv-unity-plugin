#pragma once
#include "IProcessor.h"
#include <unordered_map>
#include <memory>
#include <string>

class ProcessorRegistry
{
public:
    int         Create(const std::string& type);
    void        Destroy(int handle);
    IProcessor* Get(int handle) const;
    void        Clear();

    // Creates a fresh instance by type name — used when building processor chain
    std::unique_ptr<IProcessor> CreateInstance(const std::string& type) const;

private:
    std::unordered_map<int, std::unique_ptr<IProcessor>> registry_;
    int nextHandle_ = 0;
};
