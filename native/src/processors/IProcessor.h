#pragma once
#include <opencv2/core.hpp>
#include "../core/ResultStore.h"

class IProcessor
{
public:
    virtual ~IProcessor() = default;
    virtual void        Process(cv::Mat& frame, int handle, ResultStore& store) = 0;
    virtual const char* GetName() const = 0;
};
