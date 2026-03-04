# OpenCV Unity Plugin

Native plugin that pipes a live camera feed through an OpenCV processor chain and renders it to a Unity texture. Targets Android (arm64-v8a) with a Windows build for Editor testing.

[![Platform](https://img.shields.io/badge/platform-Android%20%7C%20Windows-green.svg)]()
[![Unity](https://img.shields.io/badge/Unity-6000.2%2B-blue.svg)]()
[![OpenCV](https://img.shields.io/badge/OpenCV-4.14-red.svg)]()
[![NDK](https://img.shields.io/badge/NDK-r26-orange.svg)]()
[![C++](https://img.shields.io/badge/C%2B%2B-17-purple.svg)]()
[![License](https://img.shields.io/badge/license-MIT-lightgrey.svg)]()

---

## How it works

Three threads, strict ownership:

- **Capture thread** — reads camera frames, handles YUV→BGR conversion and rotation, calls `Submit()` and immediately goes back to reading the next frame
- **Processor thread** — receives the submitted frame, runs it through the `IProcessor` chain in-place, then writes the result to the `TripleBuffer` and notifies Unity
- **Unity main thread** — calls `SwapFrame()`, uploads the pixel data to a `Texture2D`, then calls `OnFrameProcessed()` on any registered `ICVComponent`

The split exists because running ArUco or face detection synchronously on the capture thread caps the whole pipeline at whatever the detector costs. A Haar cascade on mid-range Android takes ~40ms, which means 25fps regardless of camera hardware. With a dedicated processor thread the camera runs at full speed and CV results lag by one frame — acceptable for AR.

The C++ side exposes a plain `extern "C"` API. Unity talks to it via P/Invoke.

`TripleBuffer` gives the processor thread a permanent write slot so it never touches the slot Unity is currently uploading. `ResultStore` uses per-handle atomic double-buffers so reading results on the main thread never blocks the processor thread writing them.

---

## Building

### Windows

```bat
cd native
rmdir /s /q build\windows
cmake -B build/windows -G "Visual Studio 17 2022" -A x64
cmake --build build/windows --config Release
```

Output lands in `Build/Windows/Release/`. Open `build/windows/OpenCVUnityPlugin.sln` for debugging in Visual Studio.

### Android

```bat
cd native
rmdir /s /q build\android
cmake -B build/android ^
  -G "NMake Makefiles" ^
  -DCMAKE_TOOLCHAIN_FILE="<NDK>\build\cmake\android.toolchain.cmake" ^
  -DANDROID_NDK="<NDK>" ^
  -DANDROID_ABI=arm64-v8a ^
  -DANDROID_PLATFORM=android-26 ^
  -DANDROID_STL=none ^
  -DCMAKE_BUILD_TYPE=Release
cmake --build build/android
```

`<NDK>` is typically `C:\Program Files\Unity\Hub\Editor\6000.2.6f2\Editor\Data\PlaybackEngines\AndroidPlayer\NDK`

**Why `ANDROID_STL=none`:** NDK r26 with NMake emits `-static-libstdc++` instead of properly linking `libc++_static.a`, which leaves `std::__ndk1::*` symbols unresolved against OpenCV's static libs. The CMakeLists works around this by linking `libc++_static.a` and `libc++abi.a` directly from the sysroot. The correct triple (`aarch64-linux-android`) is derived by stripping `-none-` and the API suffix from `ANDROID_LLVM_TRIPLE`.

---

## Unity setup

**Windows Editor** — copy `OpenCVUnityPlugin.dll` and all `opencv_*.dll` from `Build/Windows/Release/` into `Assets/OpenCVUnity/Plugins/x86_64/`. Plugin import settings: Editor + Standalone, x86_64.

**Android** — copy `libOpenCVUnityPlugin.so` into `Assets/OpenCVUnity/Plugins/Android/`. Plugin import settings: Android, ARM64. Camera permission is required in `AndroidManifest.xml`.

Add `CVPipeline` to a GameObject and assign a Quad to `outputQuad`. Any `ICVComponent` in the scene is auto-discovered on `Start()` — no manual wiring needed.

---

## Adding a processor

Implement `IProcessor` in C++ and register it in `ProcessorRegistry::CreateInstance()`:

```cpp
class MyProcessor : public IProcessor
{
public:
    // frame is BGR, modify in-place — changes appear in the Unity texture
    void Process(cv::Mat& frame, int handle, ResultStore& store) override { }
    const char* GetName() const override { return "myprocessor"; }
};

// in ProcessorRegistry::CreateInstance()
if (type == "myprocessor") return std::make_unique<MyProcessor>();
```

On the C# side, implement `ICVComponent`:

```csharp
public class MyComponent : MonoBehaviour, ICVComponent
{
    public string ProcessorType => "myprocessor";
    private int _handle;

    public void OnProcessorReady(int handle) => _handle = handle;
    public void OnFrameProcessed() { /* read results, update AR objects */ }
    public void OnCaptureStop() { }
}
```

---

## Android camera notes

The Android sensor always delivers landscape YUV NV21 frames regardless of device orientation. The plugin detects YUV on the first frame by checking `rows == height * 1.5`, converts to BGR, then rotates 90° clockwise. Texture initialization is deferred to the first frame because the actual output dimensions only become known after rotation — the requested resolution and the post-rotation resolution are swapped.

On backgrounding, `PauseCapture()` joins both threads and releases the camera device entirely. On resume both threads restart fresh and the first frame triggers the deferred init path again. `MainThreadDispatcher.Flush()` is called between pause and resume to discard any callbacks that were queued just before the threads stopped — without this they execute after resume against a not-yet-initialized texture.

---

## Known issues

- **CPU texture upload** — `LoadRawTextureData` + `Apply()` copies ~3.5MB per frame on the Unity main thread. The right fix is a native rendering plugin using `GL.IssuePluginEvent` to upload directly from C++ to the GPU, but that requires a render thread callback and Vulkan/GLES texture sharing so it's left for later.
- **One-frame result lag** — processor results always correspond to the previous frame's image.
- **No runtime orientation change** — call `StopCapture()` + `StartCapture()` if orientation changes.

---

## Requirements

| | Android | Windows |
|---|---|---|
| Unity | 6000.2.6f2+ | 6000.2.6f2+ |
| OpenCV | 4.14 static arm64-v8a | 4.14 shared x64 |
| NDK | r26 | — |
| Android API | 26+ | — |
| Compiler | Clang 18 | MSVC 2022 |

---

## License

MIT. OpenCV is Apache 2.0.