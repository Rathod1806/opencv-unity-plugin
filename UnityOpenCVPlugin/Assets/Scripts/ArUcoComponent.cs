using System;
using UnityEngine;
using UnityEngine.Events;

namespace OpenCVUnity.Components
{
    using Core;

    public class ArUcoComponent : MonoBehaviour, ICVComponent
    {
        // ---- ICVComponent -------------------------------------
        public string ProcessorType => "aruco";

        // ---- Inspector ----------------------------------------
        [Serializable]
        public class MarkerDetectedEvent : UnityEvent<int, Vector2[]> { }

        [Header("Events")]
        [Tooltip("Fired for each detected marker. Args: markerID, corners[4]")]
        public MarkerDetectedEvent OnMarkerDetectedEvent;

        [Header("Filter")]
        [Tooltip("Only fire events for these marker IDs. Empty = accept all.")]
        public int[] filterIds = new int[0];

        [Header("Pose Settings")]
        [Tooltip("Physical size of the printed marker in meters. e.g. 0.05 = 5cm")]
        public float markerSizeMeters = 0.05f;

        // ---- Code Events --------------------------------------

        public event Action<int, Vector2[]> OnMarkerDetected;

        public event Action<int, Vector3, Quaternion> OnMarkerPoseDetected;

        public event Action<ArUcoFrameData> OnFrameDetected;

        // ---- State --------------------------------------------
        private int _handle = -1;
        private bool _ready = false;

        // ---- ICVComponent -------------------------------------

        public void OnProcessorReady(int handle)
        {
            _handle = handle;
            _ready = true;
            Debug.Log($"[ArUcoComponent] Ready. Handle={handle}, MarkerSize={markerSizeMeters}m");
        }

        public void OnFrameProcessed()
        {
            if (!_ready || _handle < 0) return;

            int count = 0;

            if (NativeBindings.CVPlugin_HasArUcoResults(_handle))
                count = NativeBindings.CVPlugin_GetArUcoMarkerCount(_handle);

            // Always fire event even when count == 0 so listeners can hide objects
            if (count <= 0)
            {
                OnFrameDetected?.Invoke(new ArUcoFrameData
                {
                    Count = 0,
                    Ids = new int[0],
                    Corners = new Vector2[0][],
                    Positions = new Vector3[0],
                    Rotations = new Quaternion[0],
                    PoseValid = new bool[0]
                });
                return;
            }

            int[] ids = new int[count];
            float[] corners = new float[count * 4 * 2];
            float[] rvecs = new float[count * 3];
            float[] tvecs = new float[count * 3];
            int[] valid = new int[count];

            NativeBindings.CVPlugin_GetArUcoResults(_handle, ids, corners);
            NativeBindings.CVPlugin_GetArUcoPoses(_handle, rvecs, tvecs, valid);

            // Parse corners
            var parsedCorners = new Vector2[count][];
            for (int i = 0; i < count; i++)
            {
                parsedCorners[i] = new Vector2[4];
                for (int c = 0; c < 4; c++)
                {
                    int idx = i * 8 + c * 2;
                    parsedCorners[i][c] = new Vector2(corners[idx], corners[idx + 1]);
                }
            }

            // Parse poses
            var positions = new Vector3[count];
            var rotations = new Quaternion[count];
            var poseValids = new bool[count];

            for (int i = 0; i < count; i++)
            {
                poseValids[i] = valid[i] == 1;

                if (poseValids[i])
                {
                    positions[i] = OpenCVToUnityPosition(
                        tvecs[i * 3 + 0],
                        tvecs[i * 3 + 1],
                        tvecs[i * 3 + 2]);

                    rotations[i] = OpenCVToUnityRotation(
                        rvecs[i * 3 + 0],
                        rvecs[i * 3 + 1],
                        rvecs[i * 3 + 2]);
                }
            }

            // Build frame data
            var frameData = new ArUcoFrameData
            {
                Count = count,
                Ids = ids,
                Corners = parsedCorners,
                Positions = positions,
                Rotations = rotations,
                PoseValid = poseValids
            };

            OnFrameDetected?.Invoke(frameData);

            // Fire per-marker events
            for (int i = 0; i < count; i++)
            {
                if (!PassesFilter(ids[i])) continue;

                OnMarkerDetected?.Invoke(ids[i], parsedCorners[i]);
                OnMarkerDetectedEvent?.Invoke(ids[i], parsedCorners[i]);

                if (poseValids[i])
                    OnMarkerPoseDetected?.Invoke(ids[i], positions[i], rotations[i]);
            }
        }

        public void OnCaptureStop()
        {
            _handle = -1;
            _ready = false;
        }
        
        private Vector3 OpenCVToUnityPosition(float x, float y, float z)
        {
            return new Vector3(x, -y, z);
        }

        private Quaternion OpenCVToUnityRotation(float rx, float ry, float rz)
        {
            float angle = Mathf.Sqrt(rx * rx + ry * ry + rz * rz);

            if (angle < 1e-6f)
                return Quaternion.identity;

            Vector3 axis = new Vector3(rx / angle, ry / angle, rz / angle);

            // Flip Y axis and negate angle for left-handed conversion
            axis = new Vector3(axis.x, -axis.y, axis.z);
            angle = -angle * Mathf.Rad2Deg;

            return Quaternion.AngleAxis(angle, axis);
        }

        private bool PassesFilter(int id)
        {
            if (filterIds == null || filterIds.Length == 0) return true;
            foreach (int f in filterIds)
                if (f == id) return true;
            return false;
        }
    }

    public class ArUcoFrameData
    {
        public int Count;
        public int[] Ids;
        public Vector2[][] Corners;
        public Vector3[] Positions;
        public Quaternion[] Rotations;
        public bool[] PoseValid;
    }
}