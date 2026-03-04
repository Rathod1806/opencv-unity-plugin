using System;
using System.Runtime.InteropServices;

namespace OpenCVUnity.Core
{
    internal static class NativeBindings
    {
        private const string DLL = "OpenCVUnityPlugin";

        // ---- Logger -------------------------------------------
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        internal delegate void LogCallbackDelegate(int level, string message);

        [DllImport(DLL)] internal static extern void CVPlugin_RegisterLogCallback(LogCallbackDelegate cb);
        [DllImport(DLL)] internal static extern void CVPlugin_UnregisterLogCallback();

        // ---- Lifecycle ----------------------------------------
        [DllImport(DLL)] internal static extern bool CVPlugin_Initialize();
        [DllImport(DLL)] internal static extern void CVPlugin_Shutdown();

        // ---- Capture ------------------------------------------
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        internal delegate void FrameReadyCallback();

        [DllImport(DLL)]
        internal static extern bool CVPlugin_StartCapture(
            int deviceId, int width, int height, FrameReadyCallback callback);

        [DllImport(DLL)] internal static extern void CVPlugin_StopCapture();
        [DllImport(DLL)] internal static extern bool CVPlugin_PauseCapture();
        [DllImport(DLL)] internal static extern bool CVPlugin_ResumeCapture();
        [DllImport(DLL)] internal static extern bool CVPlugin_IsCapturing();

        // ---- Frame Data ---------------------------------------
        [DllImport(DLL)] internal static extern bool CVPlugin_SwapFrame();
        [DllImport(DLL)] internal static extern IntPtr CVPlugin_GetFrameBuffer();
        [DllImport(DLL)] internal static extern bool CVPlugin_HasFrame();
        [DllImport(DLL)] internal static extern int CVPlugin_GetFrameWidth();
        [DllImport(DLL)] internal static extern int CVPlugin_GetFrameHeight();
        [DllImport(DLL)] internal static extern int CVPlugin_GetFrameChannels();

        // ---- Processors ---------------------------------------
        [DllImport(DLL)] internal static extern int CVPlugin_CreateProcessor(string type);
        [DllImport(DLL)] internal static extern void CVPlugin_DestroyProcessor(int handle);

        [DllImport(DLL)]
        internal static extern void CVPlugin_SetProcessorChain([In] int[] handles, int count);

        [DllImport(DLL)] internal static extern void CVPlugin_ClearProcessors();

        // ---- ArUco Results ------------------------------------
        [DllImport(DLL)] internal static extern bool CVPlugin_HasArUcoResults(int handle);
        [DllImport(DLL)] internal static extern int CVPlugin_GetArUcoMarkerCount(int handle);

        [DllImport(DLL)]
        internal static extern void CVPlugin_GetArUcoResults(
            int handle, [Out] int[] outIds, [Out] float[] outCorners);

        [DllImport(DLL)]
        internal static extern void CVPlugin_GetArUcoPoses(
            int handle,
            [Out] float[] outRvecs,
            [Out] float[] outTvecs,
            [Out] int[] outValid);

        // ---- Face ---------------------------------------------
        [DllImport(DLL)] internal static extern void CVPlugin_SetFaceCascadePath(string path);
        [DllImport(DLL)] internal static extern bool CVPlugin_HasFaceResults(int handle);
        [DllImport(DLL)] internal static extern int CVPlugin_GetFaceCount(int handle);

        [DllImport(DLL)]
        internal static extern void CVPlugin_GetFaceRects(int handle, [Out] float[] outRects);
    }
}