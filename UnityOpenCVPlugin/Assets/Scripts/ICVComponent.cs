using UnityEngine;

namespace OpenCVUnity.Core
{
    /// <summary>
    /// Interface every CV feature component implements.
    /// CVPipeline auto-discovers all ICVComponent implementations
    /// in the scene and registers them before starting capture.
    ///
    /// To add a new CV feature:
    ///   1. Write the C++ processor
    ///   2. Create a MonoBehaviour implementing this interface
    ///   3. Drag it onto any GameObject in the scene
    ///   4. CVPipeline handles the rest
    /// </summary>
    public interface ICVComponent
    {
        /// <summary>
        /// The processor type string that maps to a C++ processor.
        /// Must match a registered type in ProcessorRegistry.
        /// e.g. "aruco", "edge", "grayscale"
        /// </summary>
        string ProcessorType { get; }

        /// <summary>
        /// Called by CVPipeline after the processor is created.
        /// Component receives its handle for result polling.
        /// </summary>
        void OnProcessorReady(int handle);

        /// <summary>
        /// Called by CVPipeline on the Unity main thread every frame.
        /// Component should poll its results and fire its own events here.
        /// </summary>
        void OnFrameProcessed();

        /// <summary>
        /// Called by CVPipeline when capture stops.
        /// Component should clean up any state here.
        /// </summary>
        void OnCaptureStop();
    }
}