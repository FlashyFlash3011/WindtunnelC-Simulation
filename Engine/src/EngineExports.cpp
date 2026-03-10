#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define ENGINE_EXPORTS
#include "EngineAPI.h"
#include "Engine.h"

#define E static_cast<Engine*>(h)

extern "C" {

EngineHandle Engine_Create(void* hwnd, int w, int ht) {
    try { return new Engine(static_cast<HWND>(hwnd), w, ht); }
    catch (...) { return nullptr; }
}
void  Engine_Destroy       (EngineHandle h) { delete E; }
void  Engine_Resize        (EngineHandle h, int w, int ht) { E->Resize(w,ht); }
void  Engine_Tick          (EngineHandle h) { E->Tick(); }
void  Engine_SetWindSpeed  (EngineHandle h, float s)  { E->SetWindSpeed(s); }
void  Engine_SetViscosity  (EngineHandle h, float v)  { E->SetViscosity(v); }
void  Engine_Play          (EngineHandle h) { E->Play(); }
void  Engine_Pause         (EngineHandle h) { E->Pause(); }
void  Engine_Reset         (EngineHandle h) { E->Reset(); }
int   Engine_GetStepCount  (EngineHandle h) { return E->GetStepCount(); }
float Engine_GetReynolds   (EngineHandle h) { return E->GetReynolds(); }
float Engine_GetSimTime    (EngineHandle h) { return E->GetSimTime(); }
float Engine_GetFrameTimeMs(EngineHandle h) { return E->GetFrameMs(); }

ObjectID Engine_AddSphere(EngineHandle h,float cx,float cy,float cz,float r)
    { return E->AddSphere(cx,cy,cz,r); }
ObjectID Engine_AddBox(EngineHandle h,float cx,float cy,float cz,float sx,float sy,float sz)
    { return E->AddBox(cx,cy,cz,sx,sy,sz); }
ObjectID Engine_LoadMesh(EngineHandle h, const char* p) { return E->LoadMesh(p); }
void  Engine_RemoveObject    (EngineHandle h, ObjectID id)  { E->RemoveObject(id); }
void  Engine_SetObjectTransform(EngineHandle h,ObjectID id,const float* m) { E->SetObjectTransform(id,m); }
void  Engine_GetObjectTransform(EngineHandle h,ObjectID id,float* m) { E->GetObjectTransform(id,m); }
void  Engine_SetObjectSelected (EngineHandle h,ObjectID id,int sel) { E->SetObjectSelected(id,sel!=0); }
const char* Engine_GetObjectName(EngineHandle h,ObjectID id) { return E->GetObjectName(id); }

void  Engine_SetSliceAxis    (EngineHandle h,int a)    { E->SetSliceAxis(a); }
void  Engine_SetSlicePosition(EngineHandle h,float p)  { E->SetSlicePos(p); }
void  Engine_SetActiveField  (EngineHandle h,int f)    { E->SetActiveField(f); }
void  Engine_SetParticleCount(EngineHandle h,int n)    { E->SetParticleCount(n); }
void  Engine_ShowParticles   (EngineHandle h,int v)    { E->ShowParticles(v!=0); }
void  Engine_ShowSlice       (EngineHandle h,int v)    { E->ShowSlice(v!=0); }
void  Engine_SetGizmoMode    (EngineHandle h,int m)    { E->SetGizmoMode(m); }

void  Engine_MouseDown (EngineHandle h,int x,int y,int b) { E->MouseDown(x,y,b); }
void  Engine_MouseMove (EngineHandle h,int x,int y)        { E->MouseMove(x,y); }
void  Engine_MouseUp   (EngineHandle h,int x,int y,int b) { E->MouseUp(x,y,b); }
void  Engine_MouseWheel(EngineHandle h,float d)             { E->MouseWheel(d); }

void  Engine_SetStatsCallback    (EngineHandle h,FnStatsUpdate fn,void* u)
    { E->m_cbStats=fn; E->m_cbStatsUser=u; }
void  Engine_SetTransformCallback(EngineHandle h,FnTransformChanged fn,void* u)
    { E->m_cbTransform=fn; E->m_cbTransformUser=u; }
void  Engine_SetSelectionCallback(EngineHandle h,FnObjectSelected fn,void* u)
    { E->m_cbSelect=fn; E->m_cbSelectUser=u; }

} // extern "C"
