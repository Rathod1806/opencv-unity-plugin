using System;
using System.Collections;
using System.IO;
using UnityEngine;
using UnityEngine.Networking;

namespace OpenCVUnity.Components
{
    using Core;

    public class FaceComponent : MonoBehaviour, ICVComponent
    {

        public string ProcessorType => "face";

        [Header("Cascade Settings")]
        [Tooltip("Filename of the Haar cascade XML. Must be in Assets/StreamingAssets/.")]
        public string cascadeFileName = "haarcascade_frontalface_default.xml";

        public event Action<FaceFrameData> OnFrameDetected;
        private int _handle = -1;
        private bool _ready = false;       

        public void OnProcessorReady(int handle)
        {
            _handle = handle;

            // Kick off cascade loading — async on Android, sync on Windows/Editor
            StartCoroutine(LoadCascadeRoutine());

            Debug.Log($"[FaceComponent] Ready. Handle={handle}");
        }

        public void OnFrameProcessed()
        {
            if (!_ready || _handle < 0) return;

            int count = 0;

            if (NativeBindings.CVPlugin_HasFaceResults(_handle))
                count = NativeBindings.CVPlugin_GetFaceCount(_handle);

            if (count <= 0)
            {
                OnFrameDetected?.Invoke(new FaceFrameData
                {
                    Count = 0,
                    Rects = new Rect[0]
                });
                return;
            }

            float[] rects = new float[count * 4];
            NativeBindings.CVPlugin_GetFaceRects(_handle, rects);

            var parsedRects = new Rect[count];
            for (int i = 0; i < count; i++)
            {
                parsedRects[i] = new Rect(
                    rects[i * 4 + 0],
                    rects[i * 4 + 1],
                    rects[i * 4 + 2],
                    rects[i * 4 + 3]
                );
            }

            OnFrameDetected?.Invoke(new FaceFrameData
            {
                Count = count,
                Rects = parsedRects
            });
        }

        public void OnCaptureStop()
        {
            _handle = -1;
            _ready = false;
        }        

        private IEnumerator LoadCascadeRoutine()
        {
            string srcPath = Path.Combine(Application.streamingAssetsPath, cascadeFileName);
            string destPath = Path.Combine(Application.persistentDataPath, cascadeFileName);

#if UNITY_ANDROID && !UNITY_EDITOR
            // On Android, StreamingAssets lives inside the APK.
            // UnityWebRequest is the only way to read it — then write to persistentDataPath
            // which is a real writable directory OpenCV can access.
            bool needsCopy = !File.Exists(destPath);

            if (needsCopy)
            {
                Debug.Log($"[FaceComponent] Copying cascade to persistent storage...");

                using var www = UnityWebRequest.Get(srcPath);
                yield return www.SendWebRequest();

                if (www.result != UnityWebRequest.Result.Success)
                {
                    Debug.LogError($"[FaceComponent] Failed to load cascade from APK: {www.error}\n" +
                                   $"Make sure {cascadeFileName} is in Assets/StreamingAssets/");
                    yield break;
                }

                File.WriteAllBytes(destPath, www.downloadHandler.data);
                Debug.Log($"[FaceComponent] Cascade copied to: {destPath}");
            }
            else
            {
                Debug.Log($"[FaceComponent] Cascade already exists at: {destPath}");
            }

            SetCascadePath(destPath);
#else            
            yield return null; // keep as coroutine for consistency

            if (File.Exists(srcPath))
            {
                SetCascadePath(srcPath);
            }
            else
            {
                Debug.LogError($"[FaceComponent] Cascade file not found at: {srcPath}\n" +
                               $"Place {cascadeFileName} in Assets/StreamingAssets/");
            }
#endif
        }

        private void SetCascadePath(string path)
        {
            NativeBindings.CVPlugin_SetFaceCascadePath(path);
            _ready = true;
            Debug.Log($"[FaceComponent] Cascade path set: {path}");
        }
    }

    public class FaceFrameData
    {
        public int Count;
        public Rect[] Rects; // image-space pixel rects: x, y, width, height
    }
}