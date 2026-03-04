#pragma once
#include "../IProcessor.h"

class EdgeProcessor : public IProcessor
{
public:
    explicit EdgeProcessor(double threshold1 = 50.0, double threshold2 = 150.0);
    void        Process(cv::Mat& frame, int handle, ResultStore& store) override;
    const char* GetName() const override { return "edge"; }
private:
    double threshold1_;
    double threshold2_;
};
