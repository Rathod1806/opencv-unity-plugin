#pragma once
#include "../IProcessor.h"

class GrayscaleProcessor : public IProcessor
{
public:
    void        Process(cv::Mat& frame, int handle, ResultStore& store) override;
    const char* GetName() const override { return "grayscale"; }
};
