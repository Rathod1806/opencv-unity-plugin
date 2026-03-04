using System;
using System.Collections.Concurrent;
using UnityEngine;

namespace OpenCVUnity.Core
{
    public class MainThreadDispatcher : MonoBehaviour
    {      
        private const int MaxPendingFrames = 3;

        private static MainThreadDispatcher _instance;
        private readonly ConcurrentQueue<Action> _queue = new ConcurrentQueue<Action>();

        public static MainThreadDispatcher Instance
        {
            get
            {
                if (_instance == null)
                    CreateInstance();
                return _instance;
            }
        }

        private static void CreateInstance()
        {
            var go = new GameObject("[MainThreadDispatcher]");
            DontDestroyOnLoad(go);
            _instance = go.AddComponent<MainThreadDispatcher>();
        }

        public void Enqueue(Action action)
        {
            if (action == null) return;

            // Latest-wins: drop oldest if at capacity
            while (_queue.Count >= MaxPendingFrames)
                _queue.TryDequeue(out _);

            _queue.Enqueue(action);
        }

        public void Flush()
        {
            int dropped = 0;
            while (_queue.TryDequeue(out _)) dropped++;
            if (dropped > 0)
                Debug.Log($"[MainThreadDispatcher] Flushed {dropped} stale action(s).");
        }

        private void Update()
        {
            while (_queue.TryDequeue(out Action action))
            {
                try { action?.Invoke(); }
                catch (Exception e) { Debug.LogError($"[MainThreadDispatcher] {e}"); }
            }
        }

        private void OnDestroy()
        {
            if (_instance == this) _instance = null;
        }
    }
}