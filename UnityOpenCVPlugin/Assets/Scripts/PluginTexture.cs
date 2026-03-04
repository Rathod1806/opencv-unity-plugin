using System;
using UnityEngine;

namespace OpenCVUnity.Core
{
    public class PluginTexture : MonoBehaviour
    {
        private Texture2D _texture;
        private int _width;
        private int _height;
        private int _channels;

        public Texture2D Texture => _texture;
        public bool IsInitialized { get; private set; }

        public void Initialize(int width, int height, int channels)
        {
            // Clean up previous texture if reinitializing (e.g. after resume)
            if (_texture != null)
                Destroy(_texture);

            _width = width;
            _height = height;
            _channels = channels;

            _texture = new Texture2D(width, height, TextureFormat.RGBA32, false);
            _texture.filterMode = FilterMode.Bilinear;

            var rend = GetComponent<Renderer>();
            if (rend != null)
                rend.material.mainTexture = _texture;

            IsInitialized = true;
        }

        public void ResetInitialized()
        {
            IsInitialized = false;

            // Clear renderer so the quad shows nothing while the camera is paused
            var rend = GetComponent<Renderer>();
            if (rend != null)
                rend.material.mainTexture = null;

            if (_texture != null)
            {
                Destroy(_texture);
                _texture = null;
            }
        }

        public void UpdateTexture()
        {
            if (!IsInitialized || _texture == null) return;

            // Atomically promote the latest written frame to the read slot.
            // Returns false if no new frame since the last call — skip upload.
            if (!NativeBindings.CVPlugin_SwapFrame()) return;

            IntPtr buffer = NativeBindings.CVPlugin_GetFrameBuffer();
            if (buffer == IntPtr.Zero) return;

            int byteSize = _width * _height * _channels;
            _texture.LoadRawTextureData(buffer, byteSize);
            _texture.Apply(false); // false = skip mipmap update
        }

        private void OnDestroy()
        {
            if (_texture != null)
                Destroy(_texture);
        }
    }
}