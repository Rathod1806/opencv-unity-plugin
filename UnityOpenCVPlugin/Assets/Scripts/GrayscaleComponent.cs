using UnityEngine;

namespace OpenCVUnity.Components
{
    using Core;

    public class GrayscaleComponent : MonoBehaviour, ICVComponent
    {
        public string ProcessorType => "grayscale";

        public void OnProcessorReady(int handle)
        {
            Debug.Log("[GrayscaleComponent] Ready.");
        }

        public void OnFrameProcessed()
        {
            // Grayscale is purely visual — no result data to poll
        }

        public void OnCaptureStop() { }
    }
}