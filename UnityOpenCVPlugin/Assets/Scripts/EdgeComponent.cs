using UnityEngine;

namespace OpenCVUnity.Components
{
    using Core;

    public class EdgeComponent : MonoBehaviour, ICVComponent
    {
        public string ProcessorType => "edge";

        public void OnProcessorReady(int handle)
        {
            Debug.Log("[EdgeComponent] Ready.");
        }

        public void OnFrameProcessed()
        {
            // Edge detection is purely visual — no result data to poll
        }

        public void OnCaptureStop() { }
    }
}