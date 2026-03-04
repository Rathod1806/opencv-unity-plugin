#pragma once
#include "TripleBuffer.h"
#include "ProcessorThread.h"
#include "ResultStore.h"
#include "../processors/IProcessor.h"

#include <opencv2/videoio.hpp>
#include <atomic>
#include <functional>
#include <memory>
#include <thread>
#include <vector>

class CaptureManager
{
public:
    using FrameCallback = std::function<void()>;

    CaptureManager();
    ~CaptureManager();

    bool Start(int deviceId, int width, int height, FrameCallback callback);
    void Stop();

    // Pause/Resume — used by Android app lifecycle
    void Pause();
    bool Resume();

    bool IsRunning()  const { return running_.load(); }
    int  GetWidth()   const { return width_;    }
    int  GetHeight()  const { return height_;   }
    int  GetChannels()const { return channels_; }

    // SwapToRead() atomically promotes the latest written frame to the read slot.
    // Must return true before GetFrameBuffer() returns valid data.
    // Called from main thread (Unity Update / texture upload).
    bool           SwapToRead();
    const uint8_t* GetFrameBuffer() const;
    bool           HasFrame()       const;

    ResultStore&   GetResultStore() { return resultStore_; }

    // Set the ordered processor chain — forwarded to ProcessorThread.
    // Call before Start() or after Stop().
    void SetProcessors(std::vector<std::pair<int, std::unique_ptr<IProcessor>>> processors);
    void ClearProcessors();

private:
    void CaptureLoop();

    cv::VideoCapture              capture_;
    std::unique_ptr<TripleBuffer> buffer_;
    ResultStore                   resultStore_;
    ProcessorThread               processorThread_;

    std::thread       captureThread_;
    std::atomic<bool> running_{ false };

    int width_    = 0;
    int height_   = 0;
    int channels_ = 4;

    FrameCallback onFrameReady_;

    // Saved params for Resume()
    int savedDeviceId_        = 0;
    int savedRequestedWidth_  = 0;
    int savedRequestedHeight_ = 0;

    CaptureManager(const CaptureManager&)            = delete;
    CaptureManager& operator=(const CaptureManager&) = delete;
};
