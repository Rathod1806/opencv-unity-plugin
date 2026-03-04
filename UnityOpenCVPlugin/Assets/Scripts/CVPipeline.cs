using System.Collections.Generic;
using AOT;
using UnityEngine;
#if UNITY_ANDROID
using UnityEngine.Android;
#endif

namespace OpenCVUnity.Pipeline
{
    using Core;

    /// <summary>
    /// Orchestrates the OpenCV capture pipeline.
    ///
    /// CVPipeline does NOT know about specific CV features.
    /// It auto-discovers all ICVComponent implementations in the scene,
    /// registers their processors with the C++ ProcessorThread, and drives
    /// their per-frame callbacks on the Unity main thread.
    /// </summary>
    public class CVPipeline : MonoBehaviour
    {
        [Header("Capture Settings")]
        public int deviceId = 0;

        [Tooltip("Landscape resolution width. Portrait requests height x width automatically.")]
        public int landscapeWidth = 1280;
        public int landscapeHeight = 720;

        [Header("Output")]
        [Tooltip("Quad that displays the camera feed.")]
        public GameObject outputQuad;

        [Tooltip("Use AspectFill scaling — quad covers full screen, preserving frame aspect ratio.")]
        public bool fitQuadToScreen = true;

        [Header("Auto Start")]
        public bool autoStart = true;
        
        private static CVPipeline _instance;
        private PluginTexture _pluginTexture;
        private List<int> _processorHandles = new List<int>();
        private List<ICVComponent> _components = new List<ICVComponent>();

        private static NativeBindings.FrameReadyCallback _frameCallback;
        private static NativeBindings.LogCallbackDelegate _logCallback;

        private bool _running;
        public bool IsRunning => _running;

        private void Awake() { _instance = this; }

        private void Start()
        {
            if (!autoStart) return;

#if UNITY_ANDROID
            if (!Permission.HasUserAuthorizedPermission(Permission.Camera))
            {
                var callbacks = new PermissionCallbacks();
                callbacks.PermissionGranted += _ => StartCapture();
                callbacks.PermissionDenied += _ =>
                    Debug.LogError("[CVPipeline] Camera permission denied.");
                callbacks.PermissionDeniedAndDontAskAgain += _ =>
                    Debug.LogError("[CVPipeline] Camera permission permanently denied.");
                Permission.RequestUserPermission(Permission.Camera, callbacks);
            }
            else
            {
                StartCapture();
            }
#else
            StartCapture();
#endif
        }

        private void OnDestroy() => StopCapture();
        private void OnApplicationQuit() => StopCapture();

        private void OnApplicationPause(bool paused)
        {
            if (!_running) return;

            if (paused)
            {
                NativeBindings.CVPlugin_PauseCapture();
                MainThreadDispatcher.Instance.Flush();
                _pluginTexture?.ResetInitialized();

                Debug.Log("[CVPipeline] Paused.");
            }
            else
            {                
                if (!NativeBindings.CVPlugin_ResumeCapture())
                {
                    Debug.LogError("[CVPipeline] Failed to resume camera. Try restarting.");
                    return;
                }
                Debug.Log("[CVPipeline] Resumed.");
            }
        }

        // ---- Public API ---------------------------------------

        public void StartCapture()
        {
            if (_running)
            {
                Debug.LogWarning("[CVPipeline] Already running.");
                return;
            }

            var _ = MainThreadDispatcher.Instance; // ensure dispatcher exists before threads start
            RegisterLogger();

            if (!NativeBindings.CVPlugin_Initialize())
            {
                Debug.LogError("[CVPipeline] Plugin init failed.");
                return;
            }

            DiscoverAndRegisterComponents();

            _frameCallback = OnFrameReady;            
            bool isPortrait = Screen.height > Screen.width;
            int reqW = isPortrait ? landscapeHeight : landscapeWidth;
            int reqH = isPortrait ? landscapeWidth : landscapeHeight;

            Debug.Log($"[CVPipeline] Requesting {reqW}x{reqH} " +
                      $"({(isPortrait ? "portrait" : "landscape")})");

            if (!NativeBindings.CVPlugin_StartCapture(deviceId, reqW, reqH, _frameCallback))
            {
                Debug.LogError("[CVPipeline] StartCapture failed.");
                NativeBindings.CVPlugin_Shutdown();
                return;
            }

            if (outputQuad != null)
            {
                _pluginTexture = outputQuad.GetComponent<PluginTexture>()
                              ?? outputQuad.AddComponent<PluginTexture>();
            }

            _running = true;
            Debug.Log($"[CVPipeline] Started with {_components.Count} component(s).");
        }

        public void StopCapture()
        {
            if (!_running) return;

            NativeBindings.CVPlugin_StopCapture();
            NativeBindings.CVPlugin_ClearProcessors();

            foreach (int h in _processorHandles)
                NativeBindings.CVPlugin_DestroyProcessor(h);

            _processorHandles.Clear();

            foreach (var c in _components) c.OnCaptureStop();
            _components.Clear();

            NativeBindings.CVPlugin_Shutdown();
            UnregisterLogger();

            _running = false;
            Debug.Log("[CVPipeline] Stopped.");
        }

        // ---- Component Discovery ------------------------------

        private void DiscoverAndRegisterComponents()
        {
            _components.Clear();
            _processorHandles.Clear();

            var handles = new List<int>();

            foreach (var mb in FindObjectsByType<MonoBehaviour>(FindObjectsSortMode.None))
            {
                if (mb is not ICVComponent component) continue;

                int handle = NativeBindings.CVPlugin_CreateProcessor(component.ProcessorType);
                if (handle < 0)
                {
                    Debug.LogWarning($"[CVPipeline] Unknown type '{component.ProcessorType}' " +
                                     $"on {mb.gameObject.name}. Skipping.");
                    continue;
                }

                _components.Add(component);
                _processorHandles.Add(handle);
                handles.Add(handle);
                component.OnProcessorReady(handle);

                Debug.Log($"[CVPipeline] Registered '{component.ProcessorType}' " +
                          $"from {mb.gameObject.name} (handle={handle})");
            }

            if (handles.Count > 0)
                NativeBindings.CVPlugin_SetProcessorChain(handles.ToArray(), handles.Count);
        }

        // ---- Frame Callback -----------------------------------

        [MonoPInvokeCallback(typeof(NativeBindings.FrameReadyCallback))]
        private static void OnFrameReady()
        {
            // Called from C++ capture thread — must not touch Unity APIs here.
            // Enqueue to MainThreadDispatcher (bounded, drops oldest if full).
            MainThreadDispatcher.Instance.Enqueue(() =>
            {
                if (_instance == null) return;                
                if (_instance._pluginTexture != null &&
                    !_instance._pluginTexture.IsInitialized)
                {
                    int w = NativeBindings.CVPlugin_GetFrameWidth();
                    int h = NativeBindings.CVPlugin_GetFrameHeight();
                    int ch = NativeBindings.CVPlugin_GetFrameChannels();

                    Debug.Log($"[CVPipeline] First frame: actual {w}x{h} ch:{ch}");

                    _instance._pluginTexture.Initialize(w, h, ch);

                    if (_instance.fitQuadToScreen)
                        _instance.FitQuadToScreenAspectFill(w, h);
                }
                
                _instance._pluginTexture?.UpdateTexture();
                foreach (var component in _instance._components)
                    component.OnFrameProcessed();
            });
        }

        // ---- Logger -------------------------------------------

        private void RegisterLogger()
        {
            _logCallback = OnNativeLog;
            NativeBindings.CVPlugin_RegisterLogCallback(_logCallback);
        }

        private void UnregisterLogger()
        {
            NativeBindings.CVPlugin_UnregisterLogCallback();
            _logCallback = null;
        }

        [MonoPInvokeCallback(typeof(NativeBindings.LogCallbackDelegate))]
        private static void OnNativeLog(int level, string message)
        {
            MainThreadDispatcher.Instance.Enqueue(() =>
            {
                switch (level)
                {
                    case 1: Debug.LogWarning($"[Native] {message}"); break;
                    case 2: Debug.LogError($"[Native] {message}"); break;
                    default: Debug.Log($"[Native] {message}"); break;
                }
            });
        }

        // ---- AspectFill Quad Scaling --------------------------

        private void FitQuadToScreenAspectFill(int frameWidth, int frameHeight)
        {
            Camera cam = Camera.main;
            if (cam == null || outputQuad == null)
            {
                Debug.LogWarning("[CVPipeline] No main camera or output quad for quad fitting.");
                return;
            }

            float dist = Vector3.Distance(cam.transform.position,
                                                   outputQuad.transform.position);
            float screenH = 2f * dist * Mathf.Tan(cam.fieldOfView * 0.5f * Mathf.Deg2Rad);
            float screenW = screenH * cam.aspect;

            float frameAspect = (float)frameWidth / frameHeight;
            float screenAspect = screenW / screenH;

            float quadW, quadH;
            if (frameAspect > screenAspect)
            {                
                quadH = screenH;
                quadW = screenH * frameAspect;
            }
            else
            {                
                quadW = screenW;
                quadH = screenW / frameAspect;
            }

            outputQuad.transform.localScale = new Vector3(quadW, quadH, 1f);

            Debug.Log($"[CVPipeline] Quad AspectFill: {quadW:F3} x {quadH:F3} " +
                      $"(screen {screenW:F3}x{screenH:F3}, frame {frameWidth}x{frameHeight})");
        }
    }
}