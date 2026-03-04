using UnityEngine;
using OpenCVUnity.Components;

public class FaceSample : MonoBehaviour
{
    private FaceComponent _face;

    private void Start()
    {
        _face = FindFirstObjectByType<FaceComponent>();
        if (_face == null)
        {
            Debug.LogError("[FaceSample] No FaceComponent found in scene.");
            return;
        }
        _face.OnFrameDetected += OnFrameDetected;
    }

    private void OnDestroy()
    {
        if (_face != null)
            _face.OnFrameDetected -= OnFrameDetected;
    }

    private void OnFrameDetected(FaceFrameData data)
    {
        if (data.Count > 0)
            Debug.Log($"[FaceSample] Detected {data.Count} face(s).");
    }
}