using System.Collections.Generic;
using UnityEngine;
using OpenCVUnity.Components;

public class ArUcoPoseSample : MonoBehaviour
{
    [Header("Tracked Object")]
    [Tooltip("Prefab to spawn on each detected marker.")]
    public GameObject trackedObjectPrefab;

    [Tooltip("Scale multiplier relative to marker size. 1.0 = same size as marker.")]
    public float objectScale = 2.0f;

    private Dictionary<int, GameObject> _trackedObjects = new Dictionary<int, GameObject>();
    private ArUcoComponent _aruco;

    private void Start()
    {
        _aruco = FindFirstObjectByType<ArUcoComponent>();
        if (_aruco == null)
        {
            Debug.LogError("[ArUcoPoseSample] No ArUcoComponent found in scene.");
            return;
        }
        _aruco.OnFrameDetected += OnFrameDetected;
        Debug.Log("[ArUcoPoseSample] Subscribed to OnFrameDetected.");
    }

    private void OnDestroy()
    {
        if (_aruco != null)
            _aruco.OnFrameDetected -= OnFrameDetected;
    }

    private void OnFrameDetected(ArUcoFrameData data)
    {
        var seenIds = new HashSet<int>();
        Camera cam = Camera.main;

        for (int i = 0; i < data.Count; i++)
        {
            if (!data.PoseValid[i]) continue;

            int id = data.Ids[i];
            seenIds.Add(id);

            if (!_trackedObjects.TryGetValue(id, out GameObject obj))
            {
                obj = trackedObjectPrefab != null
                    ? Instantiate(trackedObjectPrefab)
                    : GameObject.CreatePrimitive(PrimitiveType.Cube);

                obj.name = $"ArUco_Marker_{id}";
                obj.transform.localScale = Vector3.one * _aruco.markerSizeMeters * objectScale;
                _trackedObjects[id] = obj;
                Debug.Log($"[ArUcoPoseSample] Spawned object for marker ID {id}");
            }

            obj.SetActive(true);

            Vector3 localPos = data.Positions[i];
            Vector3 worldPos = cam.transform.TransformPoint(localPos);

            obj.transform.position = worldPos;
            obj.transform.rotation = cam.transform.rotation * data.Rotations[i];
        }
        
        foreach (var kvp in _trackedObjects)
        {
            if (!seenIds.Contains(kvp.Key))
                kvp.Value.SetActive(false);
        }
    }
}