#pragma once
#include "ResultStore.h"
#include "TripleBuffer.h"
#include "../processors/IProcessor.h"

#include <opencv2/core.hpp>
#include <atomic>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

class ProcessorThread
{
public:
    using FrameCallback = std::function<void()>;

    ProcessorThread();
    ~ProcessorThread();

    void Start(ResultStore* resultStore, TripleBuffer* frameBuffer,
               FrameCallback onFrameReady);

    void Stop();

    void Submit(const cv::Mat& bgrFrame);

    void SetProcessors(std::vector<std::pair<int, std::unique_ptr<IProcessor>>> processors);

    void ClearProcessors();

    bool IsRunning() const { return running_.load(); }

    int  Width()    const { return width_;    }
    int  Height()   const { return height_;   }
    int  Channels() const { return channels_; }

    void SetFrameDimensions(int w, int h, int channels);

private:
    void ProcessLoop();

    std::thread             thread_;
    std::atomic<bool>       running_{ false };

    std::mutex              frameMutex_;
    std::condition_variable frameCV_;
    cv::Mat                 pendingFrame_;
    bool                    hasPending_{ false };

    ResultStore*    resultStore_{ nullptr };
    TripleBuffer*   frameBuffer_{ nullptr };
    FrameCallback   onFrameReady_;

    int width_    = 0;
    int height_   = 0;
    int channels_ = 4;

    std::vector<std::pair<int, std::unique_ptr<IProcessor>>> processors_;
    std::mutex processorsMutex_;

    ProcessorThread(const ProcessorThread&)            = delete;
    ProcessorThread& operator=(const ProcessorThread&) = delete;
};