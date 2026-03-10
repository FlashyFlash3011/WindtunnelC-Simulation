// C++/CLI — compiled with /clr
#include "EngineWrapper.h"
#include <msclr/marshal_cppstd.h>

using namespace System;
using namespace System::Runtime::InteropServices;
using namespace msclr::interop;
using namespace WindtunnelBridge;

// ── Constructor / Destructor ──────────────────────────────────────────────────
EngineWrapper::EngineWrapper(IntPtr hwnd, int width, int height) {
    m_handle = Engine_Create(hwnd.ToPointer(), width, height);
    if (!m_handle)
        throw gcnew System::Exception(
            "Engine_Create failed. Verify OpenGL 4.5 driver support.");

    m_selfGCH = GCHandle::Alloc(this);
    RegisterCallbacks();
}

EngineWrapper::~EngineWrapper() { Cleanup(); }
EngineWrapper::!EngineWrapper() { Cleanup(); }

void EngineWrapper::Cleanup() {
    if (m_handle) {
        Engine_Destroy(m_handle);
        m_handle = nullptr;
    }
    if (m_statsGCH.IsAllocated)     m_statsGCH.Free();
    if (m_transformGCH.IsAllocated) m_transformGCH.Free();
    if (m_selectGCH.IsAllocated)    m_selectGCH.Free();
    if (m_selfGCH.IsAllocated)      m_selfGCH.Free();
}

// ── Lifecycle ─────────────────────────────────────────────────────────────────
void EngineWrapper::Tick()              { if(m_handle) Engine_Tick(m_handle); }
void EngineWrapper::Resize(int w, int h){ if(m_handle) Engine_Resize(m_handle,w,h); }

// ── Simulation ────────────────────────────────────────────────────────────────
void   EngineWrapper::SetWindSpeed(double s)   { if(m_handle) Engine_SetWindSpeed(m_handle,(float)s); }
void   EngineWrapper::SetViscosity(double v)   { if(m_handle) Engine_SetViscosity(m_handle,(float)v); }
void   EngineWrapper::Play()                   { if(m_handle) Engine_Play(m_handle); }
void   EngineWrapper::Pause()                  { if(m_handle) Engine_Pause(m_handle); }
void   EngineWrapper::Reset()                  { if(m_handle) Engine_Reset(m_handle); }
int    EngineWrapper::GetStepCount()           { return m_handle ? Engine_GetStepCount(m_handle) : 0; }
double EngineWrapper::GetReynoldsNumber()      { return m_handle ? Engine_GetReynolds(m_handle) : 0; }
double EngineWrapper::GetSimTime()             { return m_handle ? Engine_GetSimTime(m_handle) : 0; }
double EngineWrapper::GetFrameTimeMs()         { return m_handle ? Engine_GetFrameTimeMs(m_handle) : 0; }

// ── Objects ───────────────────────────────────────────────────────────────────
unsigned int EngineWrapper::AddSphere(double cx,double cy,double cz,double r) {
    return m_handle ? Engine_AddSphere(m_handle,(float)cx,(float)cy,(float)cz,(float)r) : INVALID_OBJECT;
}
unsigned int EngineWrapper::AddBox(double cx,double cy,double cz,double sx,double sy,double sz) {
    return m_handle ? Engine_AddBox(m_handle,(float)cx,(float)cy,(float)cz,(float)sx,(float)sy,(float)sz) : INVALID_OBJECT;
}
unsigned int EngineWrapper::LoadMesh(System::String^ path) {
    if (!m_handle) return INVALID_OBJECT;
    std::string p = marshal_as<std::string>(path);
    return Engine_LoadMesh(m_handle, p.c_str());
}
void EngineWrapper::RemoveObject(unsigned int id)   { if(m_handle) Engine_RemoveObject(m_handle,id); }

void EngineWrapper::SetObjectTransform(unsigned int id, array<float>^ mat4x4) {
    if (!m_handle || mat4x4->Length < 16) return;
    pin_ptr<float> p = &mat4x4[0];
    Engine_SetObjectTransform(m_handle, id, p);
}
array<float>^ EngineWrapper::GetObjectTransform(unsigned int id) {
    auto arr = gcnew array<float>(16);
    if (m_handle) {
        pin_ptr<float> p = &arr[0];
        Engine_GetObjectTransform(m_handle, id, p);
    }
    return arr;
}
void EngineWrapper::SetObjectSelected(unsigned int id, bool sel) {
    if(m_handle) Engine_SetObjectSelected(m_handle,id,sel?1:0);
}
System::String^ EngineWrapper::GetObjectName(unsigned int id) {
    if (!m_handle) return System::String::Empty;
    const char* n = Engine_GetObjectName(m_handle,id);
    return n ? gcnew System::String(n) : System::String::Empty;
}

// ── Visualisation ─────────────────────────────────────────────────────────────
void EngineWrapper::SetSliceAxis    (int a)    { if(m_handle) Engine_SetSliceAxis(m_handle,a); }
void EngineWrapper::SetSlicePosition(double p) { if(m_handle) Engine_SetSlicePosition(m_handle,(float)p); }
void EngineWrapper::SetActiveField  (int f)    { if(m_handle) Engine_SetActiveField(m_handle,f); }
void EngineWrapper::SetParticleCount(int n)    { if(m_handle) Engine_SetParticleCount(m_handle,n); }
void EngineWrapper::ShowParticles   (bool v)   { if(m_handle) Engine_ShowParticles(m_handle,v?1:0); }
void EngineWrapper::ShowSlice       (bool v)   { if(m_handle) Engine_ShowSlice(m_handle,v?1:0); }
void EngineWrapper::SetGizmoMode    (int m)    { if(m_handle) Engine_SetGizmoMode(m_handle,m); }

// ── Input ─────────────────────────────────────────────────────────────────────
void EngineWrapper::MouseDown (int x,int y,int b){ if(m_handle) Engine_MouseDown(m_handle,x,y,b); }
void EngineWrapper::MouseMove (int x,int y)      { if(m_handle) Engine_MouseMove(m_handle,x,y); }
void EngineWrapper::MouseUp   (int x,int y,int b){ if(m_handle) Engine_MouseUp(m_handle,x,y,b); }
void EngineWrapper::MouseWheel(float d)           { if(m_handle) Engine_MouseWheel(m_handle,d); }

// ── Callbacks ─────────────────────────────────────────────────────────────────
void EngineWrapper::RegisterCallbacks() {
    IntPtr self = GCHandle::ToIntPtr(m_selfGCH);

    m_statsDel = gcnew NativeStatsDelegate(&EngineWrapper::OnNativeStats);
    m_statsGCH = GCHandle::Alloc(m_statsDel);
    Engine_SetStatsCallback(m_handle,
        (FnStatsUpdate)Marshal::GetFunctionPointerForDelegate(m_statsDel).ToPointer(),
        self.ToPointer());

    m_transformDel = gcnew NativeTransformDelegate(&EngineWrapper::OnNativeTransform);
    m_transformGCH = GCHandle::Alloc(m_transformDel);
    Engine_SetTransformCallback(m_handle,
        (FnTransformChanged)Marshal::GetFunctionPointerForDelegate(m_transformDel).ToPointer(),
        self.ToPointer());

    m_selectDel = gcnew NativeSelectDelegate(&EngineWrapper::OnNativeSelect);
    m_selectGCH = GCHandle::Alloc(m_selectDel);
    Engine_SetSelectionCallback(m_handle,
        (FnObjectSelected)Marshal::GetFunctionPointerForDelegate(m_selectDel).ToPointer(),
        self.ToPointer());
}

void EngineWrapper::OnNativeStats(int step, float t, float re, float ms, IntPtr user) {
    auto w = (EngineWrapper^)GCHandle::FromIntPtr(user).Target;
    if (w) w->StatsUpdated(step, t, re, ms);
}

void EngineWrapper::OnNativeTransform(unsigned int id, IntPtr mat4ptr, IntPtr user) {
    auto w = (EngineWrapper^)GCHandle::FromIntPtr(user).Target;
    if (!w) return;
    auto arr = gcnew array<float>(16);
    auto* raw = static_cast<float*>(mat4ptr.ToPointer());
    for (int i=0; i<16; i++) arr[i] = raw[i];
    w->TransformChanged(id, arr);
}

void EngineWrapper::OnNativeSelect(unsigned int id, IntPtr user) {
    auto w = (EngineWrapper^)GCHandle::FromIntPtr(user).Target;
    if (w) w->ObjectSelected(id);
}
