#pragma once
// C++/CLI managed header — compiled with /clr

#include "EngineAPI.h"
#include <msclr/marshal_cppstd.h>

using namespace System;
using namespace System::Runtime::InteropServices;

namespace WindtunnelBridge {

[UnmanagedFunctionPointer(CallingConvention::Cdecl)]
public delegate void NativeStatsDelegate    (int step, float simTime, float re, float frameMs, IntPtr user);
[UnmanagedFunctionPointer(CallingConvention::Cdecl)]
public delegate void NativeTransformDelegate(unsigned int id, IntPtr mat4, IntPtr user);
[UnmanagedFunctionPointer(CallingConvention::Cdecl)]
public delegate void NativeSelectDelegate   (unsigned int id, IntPtr user);

/// <summary>
/// Managed wrapper around WindtunnelEngine.dll.
/// All engine calls happen synchronously on the calling thread (UI/render thread).
/// </summary>
public ref class EngineWrapper {
public:
    EngineWrapper(IntPtr hwnd, int width, int height);
    ~EngineWrapper();
    !EngineWrapper();

    // ── Lifecycle ─────────────────────────────────────────────────────────
    void Tick();
    void Resize(int w, int h);

    // ── Simulation ────────────────────────────────────────────────────────
    void   SetWindSpeed(double speed);
    void   SetViscosity(double viscosity);
    void   Play();
    void   Pause();
    void   Reset();
    int    GetStepCount();
    double GetReynoldsNumber();
    double GetSimTime();
    double GetFrameTimeMs();

    // ── Objects ───────────────────────────────────────────────────────────
    unsigned int AddSphere(double cx, double cy, double cz, double r);
    unsigned int AddBox   (double cx, double cy, double cz, double sx, double sy, double sz);
    unsigned int LoadMesh (System::String^ path);
    void RemoveObject      (unsigned int id);
    void SetObjectTransform(unsigned int id, array<float>^ mat4x4);
    array<float>^ GetObjectTransform(unsigned int id);
    void SetObjectSelected (unsigned int id, bool selected);
    System::String^ GetObjectName(unsigned int id);

    // ── Visualisation ─────────────────────────────────────────────────────
    void SetSliceAxis    (int axis);
    void SetSlicePosition(double pos);
    void SetActiveField  (int field);
    void SetParticleCount(int count);
    void ShowParticles   (bool show);
    void ShowSlice       (bool show);
    void SetGizmoMode    (int mode);

    // ── Input ─────────────────────────────────────────────────────────────
    void MouseDown (int x, int y, int button);
    void MouseMove (int x, int y);
    void MouseUp   (int x, int y, int button);
    void MouseWheel(float delta);

    // ── Events (fired on engine callbacks) ───────────────────────────────
    event System::Action<int, float, float, float>^ StatsUpdated;
    event System::Action<unsigned int, array<float>^>^ TransformChanged;
    event System::Action<unsigned int>^ ObjectSelected;

private:
    EngineHandle m_handle;

    // Pinned delegate refs (prevent GC collection)
    NativeStatsDelegate^     m_statsDel;
    NativeTransformDelegate^ m_transformDel;
    NativeSelectDelegate^    m_selectDel;
    GCHandle m_statsGCH, m_transformGCH, m_selectGCH;
    GCHandle m_selfGCH;   // Handle to this wrapper (passed as user ptr)

    static void OnNativeStats    (int step, float t, float re, float ms, IntPtr user);
    static void OnNativeTransform(unsigned int id, IntPtr mat4, IntPtr user);
    static void OnNativeSelect   (unsigned int id, IntPtr user);

    void RegisterCallbacks();
    void Cleanup();
};

} // namespace WindtunnelBridge
