using UnityEngine;

/// <summary>
/// Displays a live FPS counter as an on-screen overlay.
/// Shows current FPS, a rolling average, and a min/max tracker.
///
/// Usage:
///   Add to any GameObject in the scene. No other setup needed.
/// </summary>
public class FPSDisplay : MonoBehaviour
{
    [Header("Display")]
    [Tooltip("Corner of the screen to anchor the overlay.")]
    public Corner anchor = Corner.TopLeft;

    [Tooltip("Padding from the screen edge in pixels.")]
    public int padding = 20;

    [Tooltip("Font size for the overlay text.")]
    public int fontSize = 28;

    [Header("Sampling")]
    [Tooltip("How many frames to average over.")]
    public int sampleCount = 60;

    [Tooltip("How often (seconds) to refresh the displayed value.")]
    public float refreshInterval = 0.2f;

    public enum Corner { TopLeft, TopRight, BottomLeft, BottomRight }

    // ---- State ------------------------------------------------
    private float[] _samples;
    private int     _sampleIndex;
    private float   _timer;
    private string  _displayText = "FPS: --";

    private float _minFps = float.MaxValue;
    private float _maxFps = float.MinValue;

    private GUIStyle _style;

    // ---- Unity ------------------------------------------------

    private void Awake()
    {
        _samples = new float[sampleCount];
        Application.targetFrameRate = -1; // let it run free so we see true perf
    }

    private void Update()
    {
        float fps = 1f / Time.unscaledDeltaTime;

        // Rolling buffer
        _samples[_sampleIndex] = fps;
        _sampleIndex = (_sampleIndex + 1) % sampleCount;

        // Min / max
        if (fps < _minFps) _minFps = fps;
        if (fps > _maxFps) _maxFps = fps;

        // Refresh display at interval to avoid flicker
        _timer += Time.unscaledDeltaTime;
        if (_timer >= refreshInterval)
        {
            _timer = 0f;

            float avg = 0f;
            foreach (float s in _samples) avg += s;
            avg /= sampleCount;

            _displayText = $"FPS  {fps:F0}  (avg {avg:F0})\n" +
                           $"Min  {_minFps:F0}   Max {_maxFps:F0}";
        }
    }

    private void OnGUI()
    {
        if (_style == null)
        {
            _style = new GUIStyle(GUI.skin.label)
            {
                fontSize  = fontSize,
                fontStyle = FontStyle.Bold,
            };
            _style.normal.textColor = Color.white;
        }

        // Measure text size
        var content = new GUIContent(_displayText);
        Vector2 size = _style.CalcSize(content);

        // Position based on chosen corner
        float x, y;
        switch (anchor)
        {
            case Corner.TopRight:
                x = Screen.width  - size.x - padding;
                y = padding;
                break;
            case Corner.BottomLeft:
                x = padding;
                y = Screen.height - size.y - padding;
                break;
            case Corner.BottomRight:
                x = Screen.width  - size.x - padding;
                y = Screen.height - size.y - padding;
                break;
            default: // TopLeft
                x = padding;
                y = padding;
                break;
        }

        // Drop shadow for readability over any background
        var shadowStyle = new GUIStyle(_style);
        shadowStyle.normal.textColor = Color.black;
        GUI.Label(new Rect(x + 1, y + 1, size.x, size.y), content, shadowStyle);
        GUI.Label(new Rect(x,     y,     size.x, size.y), content, _style);
    }
}
