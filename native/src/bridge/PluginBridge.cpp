#include "PluginBridge.h"
#include "../core/CaptureManager.h"
#include "../core/Logger.h"
#include "../processors/ProcessorRegistry.h"
#include "../processors/features/FaceDetectorProcessor.h"

#include <memory>
#include <string>

static std::unique_ptr<CaptureManager>    gCapture;
static std::unique_ptr<ProcessorRegistry> gRegistry;
static bool                               gInitialized = false;
static std::string                        gFaceCascadePath;

// ---- Logger -----------------------------------------------

void CVPlugin_RegisterLogCallback(LogCallbackFn callback)
{
    Logger::RegisterCallback(reinterpret_cast<LogCallback>(callback));
    CVLog(LogLevel::Info, "Log callback registered.");
}

void CVPlugin_UnregisterLogCallback()
{
    CVLog(LogLevel::Info, "Log callback unregistered.");
    Logger::UnregisterCallback();
}

// ---- Lifecycle --------------------------------------------

bool CVPlugin_Initialize()
{
    if (gInitialized)
    {
        CVLog(LogLevel::Warning, "Already initialized.");
        return false;
    }
    gCapture     = std::make_unique<CaptureManager>();
    gRegistry    = std::make_unique<ProcessorRegistry>();
    gInitialized = true;
    CVLog(LogLevel::Info, "Initialized.");
    return true;
}

void CVPlugin_Shutdown()
{
    if (!gInitialized) return;
    if (gCapture)  gCapture->Stop();
    if (gRegistry) gRegistry->Clear();
    gCapture.reset();
    gRegistry.reset();
    gInitialized = false;
    CVLog(LogLevel::Info, "Shutdown complete.");
}

// ---- Capture ----------------------------------------------

bool CVPlugin_StartCapture(int deviceId, int width, int height, FrameReadyCallback callback)
{
    if (!gInitialized || !gCapture)
    {
        CVLog(LogLevel::Error, "Not initialized.");
        return false;
    }
    return gCapture->Start(deviceId, width, height, [callback]() {
        if (callback) callback();
    });
}

void CVPlugin_StopCapture()
{
    if (gCapture) gCapture->Stop();
}

bool CVPlugin_PauseCapture()
{
    if (!gCapture) return false;
    gCapture->Pause();
    return true;
}

bool CVPlugin_ResumeCapture()
{
    return gCapture && gCapture->Resume();
}

bool CVPlugin_IsCapturing()
{
    return gCapture && gCapture->IsRunning();
}

// ---- Frame Data -------------------------------------------

bool CVPlugin_SwapFrame()
{
    return gCapture && gCapture->SwapToRead();
}

const uint8_t* CVPlugin_GetFrameBuffer()
{
    return gCapture ? gCapture->GetFrameBuffer() : nullptr;
}

bool CVPlugin_HasFrame()
{
    return gCapture && gCapture->HasFrame();
}

int CVPlugin_GetFrameWidth()    { return gCapture ? gCapture->GetWidth()    : 0; }
int CVPlugin_GetFrameHeight()   { return gCapture ? gCapture->GetHeight()   : 0; }
int CVPlugin_GetFrameChannels() { return gCapture ? gCapture->GetChannels() : 0; }

// ---- Processors -------------------------------------------

int CVPlugin_CreateProcessor(const char* type)
{
    if (!gRegistry || !type) return -1;

    int handle = gRegistry->Create(type);

    if (handle >= 0 && std::string(type) == "face" && !gFaceCascadePath.empty())
    {
        if (auto* fp = dynamic_cast<FaceDetectorProcessor*>(gRegistry->Get(handle)))
            fp->SetCascadePath(gFaceCascadePath);
    }

    return handle;
}

void CVPlugin_DestroyProcessor(int handle)
{
    if (gRegistry) gRegistry->Destroy(handle);
}

void CVPlugin_SetProcessorChain(const int* handles, int count)
{
    if (!gCapture || !gRegistry || !handles || count <= 0) return;

    std::vector<std::pair<int, std::unique_ptr<IProcessor>>> chain;
    chain.reserve(count);

    for (int i = 0; i < count; i++)
    {
        IProcessor* proto = gRegistry->Get(handles[i]);
        if (!proto)
        {
            CVLog(LogLevel::Warning, "Invalid handle " + std::to_string(handles[i]));
            continue;
        }

        auto instance = gRegistry->CreateInstance(proto->GetName());

        if (auto* fp = dynamic_cast<FaceDetectorProcessor*>(instance.get()))
            if (!gFaceCascadePath.empty())
                fp->SetCascadePath(gFaceCascadePath);

        chain.push_back({ handles[i], std::move(instance) });
    }

    gCapture->SetProcessors(std::move(chain));
    CVLog(LogLevel::Info, "Chain set with " + std::to_string(count) + " processor(s).");
}

void CVPlugin_ClearProcessors()
{
    if (gCapture) gCapture->ClearProcessors();
}

// ---- ArUco ------------------------------------------------

bool CVPlugin_HasArUcoResults(int handle)
{
    return gCapture && gCapture->GetResultStore().HasArUco(handle);
}

int CVPlugin_GetArUcoMarkerCount(int handle)
{
    if (!gCapture) return 0;
    return static_cast<int>(gCapture->GetResultStore().ReadArUco(handle).ids.size());
}

void CVPlugin_GetArUcoResults(int handle, int* outIds, float* outCorners)
{
    if (!gCapture || !outIds || !outCorners) return;
    ArUcoResult r = gCapture->GetResultStore().ReadArUco(handle);
    for (size_t i = 0; i < r.ids.size(); i++) outIds[i] = r.ids[i];
    int idx = 0;
    for (const auto& mc : r.corners) for (float v : mc) outCorners[idx++] = v;
}

void CVPlugin_GetArUcoPoses(int handle, float* outRvecs, float* outTvecs, int* outValid)
{
    if (!gCapture || !outRvecs || !outTvecs || !outValid) return;
    ArUcoResult r = gCapture->GetResultStore().ReadArUco(handle);
    for (size_t i = 0; i < r.poses.size(); i++)
    {
        const ArUcoPose& p = r.poses[i];
        outValid[i]    = p.valid ? 1 : 0;
        outRvecs[i*3]  = p.rvec[0]; outRvecs[i*3+1] = p.rvec[1]; outRvecs[i*3+2] = p.rvec[2];
        outTvecs[i*3]  = p.tvec[0]; outTvecs[i*3+1] = p.tvec[1]; outTvecs[i*3+2] = p.tvec[2];
    }
}

// ---- Face -------------------------------------------------

void CVPlugin_SetFaceCascadePath(const char* path)
{
    if (!path) return;
    gFaceCascadePath = path;
    CVLog(LogLevel::Info, "Face cascade path: " + gFaceCascadePath);
}

bool CVPlugin_HasFaceResults(int handle)
{
    return gCapture && gCapture->GetResultStore().HasFace(handle);
}

int CVPlugin_GetFaceCount(int handle)
{
    if (!gCapture) return 0;
    return static_cast<int>(gCapture->GetResultStore().ReadFace(handle).faces.size());
}

void CVPlugin_GetFaceRects(int handle, float* outRects)
{
    if (!gCapture || !outRects) return;
    FaceResult r = gCapture->GetResultStore().ReadFace(handle);
    for (size_t i = 0; i < r.faces.size(); i++)
    {
        outRects[i*4]   = r.faces[i].x;
        outRects[i*4+1] = r.faces[i].y;
        outRects[i*4+2] = r.faces[i].width;
        outRects[i*4+3] = r.faces[i].height;
    }
}
