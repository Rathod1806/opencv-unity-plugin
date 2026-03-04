#include "ProcessorThread.h"
#include "Logger.h"
#include <opencv2/imgproc.hpp>

ProcessorThread::ProcessorThread() {}

ProcessorThread::~ProcessorThread()
{
    Stop();
}

void ProcessorThread::Start(ResultStore* resultStore, TripleBuffer* frameBuffer,
                             FrameCallback onFrameReady)
{
    if (running_.load()) return;

    resultStore_  = resultStore;
    frameBuffer_  = frameBuffer;
    onFrameReady_ = onFrameReady;
    hasPending_   = false;
    running_.store(true);
    thread_ = std::thread(&ProcessorThread::ProcessLoop, this);

    CVLog(LogLevel::Info, "ProcessorThread started.");
}

void ProcessorThread::Stop()
{
    if (!running_.load()) return;

    running_.store(false);

    {
        std::lock_guard<std::mutex> lock(frameMutex_);
        hasPending_ = true; // unblock condvar wait so thread sees running_=false
    }
    frameCV_.notify_one();

    if (thread_.joinable())
        thread_.join();

    CVLog(LogLevel::Info, "ProcessorThread stopped.");
}

void ProcessorThread::Submit(const cv::Mat& bgrFrame)
{
    if (!running_.load() || bgrFrame.empty()) return;

    cv::Mat copy = bgrFrame.clone();

    {
        std::lock_guard<std::mutex> lock(frameMutex_);
        pendingFrame_ = std::move(copy);
        hasPending_   = true;
    }

    frameCV_.notify_one();
}

void ProcessorThread::SetFrameDimensions(int w, int h, int channels)
{
    width_    = w;
    height_   = h;
    channels_ = channels;
}

void ProcessorThread::SetProcessors(
    std::vector<std::pair<int, std::unique_ptr<IProcessor>>> processors)
{
    std::lock_guard<std::mutex> lock(processorsMutex_);
    processors_ = std::move(processors);
}

void ProcessorThread::ClearProcessors()
{
    std::lock_guard<std::mutex> lock(processorsMutex_);
    processors_.clear();
}

void ProcessorThread::ProcessLoop()
{
    cv::Mat workFrame;
    cv::Mat rgbaFrame;

    CVLog(LogLevel::Info, "ProcessorThread loop running.");

    while (running_.load())
    {
        {
            std::unique_lock<std::mutex> lock(frameMutex_);
            frameCV_.wait(lock, [this] { return hasPending_; });

            if (!running_.load()) break;

            // Move — no pixel copy, just a header swap
            workFrame   = std::move(pendingFrame_);
            hasPending_ = false;
        }

        if (workFrame.empty()) continue;

        // --- Run processor chain ---
        {
            std::lock_guard<std::mutex> pLock(processorsMutex_);
            for (auto& [handle, processor] : processors_)
            {
                if (processor && resultStore_)
                    processor->Process(workFrame, handle, *resultStore_);
            }
        }

        if (frameBuffer_ && width_ > 0 && height_ > 0)
        {
            cv::flip(workFrame, workFrame, 0);
            cv::cvtColor(workFrame, rgbaFrame, cv::COLOR_BGR2RGBA);
            frameBuffer_->Write(rgbaFrame.data,
                static_cast<size_t>(width_) * height_ * channels_);
        }
        
        if (onFrameReady_) onFrameReady_();
    }

    CVLog(LogLevel::Info, "ProcessorThread loop exited.");
}