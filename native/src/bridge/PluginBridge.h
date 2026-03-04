#pragma once
#include <cstdint>

#ifdef _WIN32
#ifdef OPENCV_UNITY_EXPORTS
#define PLUGIN_API __declspec(dllexport)
#else
#define PLUGIN_API __declspec(dllimport)
#endif
#else
#define PLUGIN_API __attribute__((visibility("default")))
#endif

extern "C"
{
    // ---- Logger -------------------------------------------
    typedef void (*LogCallbackFn)(int level, const char* message);
    PLUGIN_API void CVPlugin_RegisterLogCallback(LogCallbackFn callback);
    PLUGIN_API void CVPlugin_UnregisterLogCallback();

    // ---- Lifecycle ----------------------------------------
    PLUGIN_API bool CVPlugin_Initialize();
    PLUGIN_API void CVPlugin_Shutdown();

    // ---- Capture ------------------------------------------
    typedef void (*FrameReadyCallback)();
    PLUGIN_API bool CVPlugin_StartCapture(int deviceId, int width, int height,
                                          FrameReadyCallback callback);
    PLUGIN_API void CVPlugin_StopCapture();
    PLUGIN_API bool CVPlugin_PauseCapture();
    PLUGIN_API bool CVPlugin_ResumeCapture();
    PLUGIN_API bool CVPlugin_IsCapturing();

    // ---- Frame Data ---------------------------------------
    // Call CVPlugin_SwapFrame() once per Unity frame before GetFrameBuffer().
    // Returns true if a new frame was available and promoted to the read slot.
    // This corresponds to TripleBuffer::SwapToRead() — safe to call from main thread.
    PLUGIN_API bool           CVPlugin_SwapFrame();
    PLUGIN_API const uint8_t* CVPlugin_GetFrameBuffer();
    PLUGIN_API bool           CVPlugin_HasFrame();
    PLUGIN_API int            CVPlugin_GetFrameWidth();
    PLUGIN_API int            CVPlugin_GetFrameHeight();
    PLUGIN_API int            CVPlugin_GetFrameChannels();

    // ---- Processors ---------------------------------------
    PLUGIN_API int  CVPlugin_CreateProcessor(const char* type);
    PLUGIN_API void CVPlugin_DestroyProcessor(int handle);
    PLUGIN_API void CVPlugin_SetProcessorChain(const int* handles, int count);
    PLUGIN_API void CVPlugin_ClearProcessors();

    // ---- ArUco Results ------------------------------------
    PLUGIN_API bool CVPlugin_HasArUcoResults(int handle);
    PLUGIN_API int  CVPlugin_GetArUcoMarkerCount(int handle);
    PLUGIN_API void CVPlugin_GetArUcoResults(int handle, int* outIds, float* outCorners);
    PLUGIN_API void CVPlugin_GetArUcoPoses(int handle, float* outRvecs,
                                           float* outTvecs, int* outValid);

    // ---- Face ---------------------------------------------
    PLUGIN_API void CVPlugin_SetFaceCascadePath(const char* path);
    PLUGIN_API bool CVPlugin_HasFaceResults(int handle);
    PLUGIN_API int  CVPlugin_GetFaceCount(int handle);
    PLUGIN_API void CVPlugin_GetFaceRects(int handle, float* outRects);
}
