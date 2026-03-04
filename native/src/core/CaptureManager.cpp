#include "CaptureManager.h"
#include "Logger.h"
#include <opencv2/imgproc.hpp>

CaptureManager::CaptureManager() {}

CaptureManager::~CaptureManager()
{
    Stop();
}

static void NormalizeFrameToBGR(cv::Mat& frame)
{
    if (frame.empty()) return;

    switch (frame.channels())
    {
        case 1:
        {
            int totalRows = frame.rows;
            int cols      = frame.cols;
            int colorH    = (totalRows * 2) / 3;

            bool rowsDivisibleBy3 = (totalRows % 3 == 0);
            bool colorHIsEven     = (colorH % 2 == 0);
            bool colsIsEven       = (cols % 2 == 0);

            if (rowsDivisibleBy3 && colorHIsEven && colsIsEven)
                cv::cvtColor(frame, frame, cv::COLOR_YUV2BGR_NV21);
            else
                cv::cvtColor(frame, frame, cv::COLOR_GRAY2BGR);
            break;
        }
        case 3:
            break; // already BGR
        case 4:
            cv::cvtColor(frame, frame, cv::COLOR_BGRA2BGR);
            break;
        default:
            CVLog(LogLevel::Warning,
                  "Unknown frame format: " + std::to_string(frame.channels()) + " ch.");
            break;
    }
}

bool CaptureManager::Start(int deviceId, int width, int height, FrameCallback callback)
{
    if (running_.load())
    {
        CVLog(LogLevel::Warning, "Already running.");
        return false;
    }

    savedDeviceId_        = deviceId;
    savedRequestedWidth_  = width;
    savedRequestedHeight_ = height;
    onFrameReady_         = callback;

#if defined(__ANDROID__)
    capture_.open(deviceId, cv::CAP_ANDROID);
#else
    capture_.open(deviceId, cv::CAP_DSHOW);
#endif

    if (!capture_.isOpened())
    {
        CVLog(LogLevel::Error, "Failed to open camera " + std::to_string(deviceId));
        return false;
    }

    capture_.set(cv::CAP_PROP_FRAME_WIDTH,  width);
    capture_.set(cv::CAP_PROP_FRAME_HEIGHT, height);

    width_    = static_cast<int>(capture_.get(cv::CAP_PROP_FRAME_WIDTH));
    height_   = static_cast<int>(capture_.get(cv::CAP_PROP_FRAME_HEIGHT));
    channels_ = 4;

    size_t initialSize = static_cast<size_t>(
        std::max(width_, savedRequestedWidth_) * 2) *
        std::max(height_, savedRequestedHeight_) * 2 * channels_;

    buffer_ = std::make_unique<TripleBuffer>(initialSize);

    processorThread_.Start(&resultStore_, buffer_.get(), onFrameReady_);

    running_.store(true);
    captureThread_ = std::thread(&CaptureManager::CaptureLoop, this);

    CVLog(LogLevel::Info, "Started " + std::to_string(width_) + "x" + std::to_string(height_));
    return true;
}

void CaptureManager::Stop()
{
    if (!running_.load()) return;

    running_.store(false);

    processorThread_.Stop();

    if (captureThread_.joinable()) captureThread_.join();
    capture_.release();
    resultStore_.Clear();

    CVLog(LogLevel::Info, "Stopped.");
}

void CaptureManager::Pause()
{
    if (!running_.load()) return;

    running_.store(false);

    processorThread_.Stop();

    if (captureThread_.joinable()) captureThread_.join();
    capture_.release();

    CVLog(LogLevel::Info, "Paused.");
}

bool CaptureManager::Resume()
{
    if (running_.load())
    {
        CVLog(LogLevel::Warning, "Resume called but already running.");
        return false;
    }

    if (!onFrameReady_)
    {
        CVLog(LogLevel::Error, "Resume called with no frame callback — call Start() first.");
        return false;
    }

#if defined(__ANDROID__)
    capture_.open(savedDeviceId_, cv::CAP_ANDROID);
#else
    capture_.open(savedDeviceId_, cv::CAP_DSHOW);
#endif

    if (!capture_.isOpened())
    {
        CVLog(LogLevel::Error, "Resume: failed to reopen camera " +
              std::to_string(savedDeviceId_));
        return false;
    }

    capture_.set(cv::CAP_PROP_FRAME_WIDTH,  savedRequestedWidth_);
    capture_.set(cv::CAP_PROP_FRAME_HEIGHT, savedRequestedHeight_);

    // Reset dims — CaptureLoop will correct on first frame
    width_  = savedRequestedWidth_;
    height_ = savedRequestedHeight_;

    // Conservative pre-alloc again — first frame will Resize()
    size_t initSize = static_cast<size_t>(
        savedRequestedWidth_ * 2 * savedRequestedHeight_ * 2 * channels_);
    buffer_->Resize(initSize);

    processorThread_.Start(&resultStore_, buffer_.get(), onFrameReady_);

    running_.store(true);
    captureThread_ = std::thread(&CaptureManager::CaptureLoop, this);

    CVLog(LogLevel::Info, "Resumed.");
    return true;
}

bool CaptureManager::SwapToRead()
{
    return buffer_ && buffer_->SwapToRead();
}

const uint8_t* CaptureManager::GetFrameBuffer() const
{
    return buffer_ ? buffer_->GetReadPointer() : nullptr;
}

bool CaptureManager::HasFrame() const
{
    return buffer_ && buffer_->HasData();
}

void CaptureManager::SetProcessors(
    std::vector<std::pair<int, std::unique_ptr<IProcessor>>> processors)
{
    processorThread_.SetProcessors(std::move(processors));
}

void CaptureManager::ClearProcessors()
{
    processorThread_.ClearProcessors();
    resultStore_.Clear();
}

// ---------------------------------------------------------------------------
// Capture loop — camera acquisition only, no CV processing

void CaptureManager::CaptureLoop()
{
    cv::Mat rawFrame;
    bool    firstFrame = true;

    CVLog(LogLevel::Info, "Capture loop started.");

    while (running_.load())
    {
        if (!capture_.read(rawFrame) || rawFrame.empty())
        {
            CVLog(LogLevel::Warning, "Failed to read frame.");
            continue;
        }

        if (firstFrame)
        {
            CVLog(LogLevel::Info,
                  "Raw frame: " + std::to_string(rawFrame.cols) + "x" +
                  std::to_string(rawFrame.rows) + " ch:" +
                  std::to_string(rawFrame.channels()));
        }
        
        NormalizeFrameToBGR(rawFrame);
        
        if (firstFrame && (rawFrame.cols != width_ || rawFrame.rows != height_))
        {
            CVLog(LogLevel::Warning,
                  "Dim mismatch. Requested: " + std::to_string(width_) + "x" +
                  std::to_string(height_) + " Actual: " + std::to_string(rawFrame.cols) +
                  "x" + std::to_string(rawFrame.rows));
            width_  = rawFrame.cols;
            height_ = rawFrame.rows;
        }

#if defined(__ANDROID__)        
        cv::rotate(rawFrame, rawFrame, cv::ROTATE_90_CLOCKWISE);

        if (firstFrame)
        {
            width_  = rawFrame.cols;
            height_ = rawFrame.rows;
            CVLog(LogLevel::Info,
                  "After rotation: " + std::to_string(width_) + "x" + std::to_string(height_));
        }
#endif
        
        if (firstFrame)
        {
            size_t exactSize = static_cast<size_t>(width_) * height_ * channels_;
            buffer_->Resize(exactSize);
            processorThread_.SetFrameDimensions(width_, height_, channels_);
            CVLog(LogLevel::Info, "TripleBuffer resized to " +
                  std::to_string(width_) + "x" + std::to_string(height_));
            firstFrame = false;
        }

        processorThread_.Submit(rawFrame);
    }

    CVLog(LogLevel::Info, "Capture loop stopped.");
}