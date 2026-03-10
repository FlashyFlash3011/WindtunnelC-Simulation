using System;
using System.Runtime.InteropServices;
using System.Windows;
using System.Windows.Interop;
using System.Windows.Threading;
using WindtunnelBridge;

namespace WindtunnelUI.Views {

/// <summary>
/// HwndHost that owns the Win32 child window handed to the native OpenGL engine.
/// The render loop is driven by a CompositionTarget.Rendering callback so frames
/// are pumped in sync with WPF's own render thread, keeping the two in lock-step
/// without a separate timer.
/// </summary>
public sealed class ViewportHost : HwndHost {

    // ── Native helpers ────────────────────────────────────────────────────────
    [DllImport("user32.dll")] static extern IntPtr CreateWindowEx(
        int exStyle, string className, string? windowName,
        int style, int x, int y, int w, int h,
        IntPtr parent, IntPtr menu, IntPtr hInstance, IntPtr param);
    [DllImport("user32.dll")] static extern bool DestroyWindow(IntPtr hwnd);

    private const int WS_CHILD   = 0x40000000;
    private const int WS_VISIBLE = 0x10000000;
    private const int WS_CLIPCHILDREN = 0x02000000;
    private const int WS_CLIPSIBLINGS = 0x04000000;

    // ── Fields ────────────────────────────────────────────────────────────────
    private IntPtr        _hwndChild = IntPtr.Zero;
    private EngineWrapper? _engine;
    private int           _width  = 1;
    private int           _height = 1;

    // ── Events ────────────────────────────────────────────────────────────────
    public event Action<EngineWrapper>? EngineReady;

    // ── HwndHost overrides ────────────────────────────────────────────────────
    protected override HandleRef BuildWindowCore(HandleRef hwndParent) {
        _hwndChild = CreateWindowEx(
            0, "Static", null,
            WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
            0, 0, Math.Max(1, _width), Math.Max(1, _height),
            hwndParent.Handle, IntPtr.Zero, IntPtr.Zero, IntPtr.Zero);

        try {
            _engine = new EngineWrapper(new System.IntPtr(_hwndChild.ToInt64()),
                                        Math.Max(1, _width), Math.Max(1, _height));
        } catch (Exception ex) {
            MessageBox.Show($"Engine initialization failed:\n{ex.Message}",
                "OpenGL Error", MessageBoxButton.OK, MessageBoxImage.Error);
            return new HandleRef(this, _hwndChild);
        }

        EngineReady?.Invoke(_engine);

        // Hook into WPF composition for the render loop
        CompositionTarget.Rendering += OnCompositionRendering;

        return new HandleRef(this, _hwndChild);
    }

    protected override void DestroyWindowCore(HandleRef hwnd) {
        CompositionTarget.Rendering -= OnCompositionRendering;
        _engine?.Dispose();
        _engine = null;
        if (hwnd.Handle != IntPtr.Zero)
            DestroyWindow(hwnd.Handle);
    }

    // ── Resize ───────────────────────────────────────────────────────────────
    protected override void OnRenderSizeChanged(SizeChangedInfo info) {
        base.OnRenderSizeChanged(info);
        _width  = Math.Max(1, (int)info.NewSize.Width);
        _height = Math.Max(1, (int)info.NewSize.Height);
        _engine?.Resize(_width, _height);
    }

    // ── Render loop ──────────────────────────────────────────────────────────
    private void OnCompositionRendering(object? sender, EventArgs e) {
        _engine?.Tick();
    }

    // ── Mouse input ──────────────────────────────────────────────────────────
    protected override IntPtr WndProc(IntPtr hwnd, int msg, IntPtr wParam, IntPtr lParam, ref bool handled) {
        const int WM_LBUTTONDOWN = 0x0201, WM_LBUTTONUP = 0x0202;
        const int WM_RBUTTONDOWN = 0x0204, WM_RBUTTONUP = 0x0205;
        const int WM_MBUTTONDOWN = 0x0207, WM_MBUTTONUP = 0x0208;
        const int WM_MOUSEMOVE   = 0x0200;
        const int WM_MOUSEWHEEL  = 0x020A;

        if (_engine == null) return base.WndProc(hwnd, msg, wParam, lParam, ref handled);

        int lo = (short)(lParam.ToInt32() & 0xFFFF);
        int hi = (short)((lParam.ToInt32() >> 16) & 0xFFFF);

        switch (msg) {
            case WM_LBUTTONDOWN: _engine.MouseDown(lo, hi, 0); handled = true; break;
            case WM_RBUTTONDOWN: _engine.MouseDown(lo, hi, 1); handled = true; break;
            case WM_MBUTTONDOWN: _engine.MouseDown(lo, hi, 2); handled = true; break;
            case WM_LBUTTONUP:   _engine.MouseUp  (lo, hi, 0); handled = true; break;
            case WM_RBUTTONUP:   _engine.MouseUp  (lo, hi, 1); handled = true; break;
            case WM_MBUTTONUP:   _engine.MouseUp  (lo, hi, 2); handled = true; break;
            case WM_MOUSEMOVE:   _engine.MouseMove(lo, hi);    handled = true; break;
            case WM_MOUSEWHEEL: {
                short delta = (short)((wParam.ToInt32() >> 16) & 0xFFFF);
                _engine.MouseWheel(delta / 120.0f);
                handled = true;
                break;
            }
        }
        return base.WndProc(hwnd, msg, wParam, lParam, ref handled);
    }
}

}
