#pragma once
#include "Types.h"
#include "EngineAPI.h"
#include "LBMSolver.h"
#include "Voxelizer.h"
#include "Renderer.h"
#include "SceneObject.h"
#include "MeshLoader.h"
#include <vector>
#include <memory>
#include <unordered_map>
#include <chrono>
#include <string>

class Engine {
public:
    Engine(HWND hwnd, int w, int h);
    ~Engine();

    void Resize(int w, int h);
    void Tick();

    void SetWindSpeed(float physU);
    void SetViscosity(float visc);
    void Play();
    void Pause();
    void Reset();
    int   GetStepCount() const;
    float GetReynolds()  const;
    float GetSimTime()   const;
    float GetFrameMs()   const { return m_frameMs; }

    ObjectID AddSphere(float cx, float cy, float cz, float r);
    ObjectID AddBox   (float cx, float cy, float cz, float sx, float sy, float sz);
    ObjectID LoadMesh (const char* path);
    void     RemoveObject(ObjectID id);
    void     SetObjectTransform(ObjectID id, const float* mat4);
    void     GetObjectTransform(ObjectID id, float* mat4) const;
    void     SetObjectSelected (ObjectID id, bool sel);
    const char* GetObjectName  (ObjectID id) const;

    void SetSliceAxis   (int a);
    void SetSlicePos    (float p);
    void SetActiveField (int f);
    void SetParticleCount(int n);
    void ShowParticles  (bool v);
    void ShowSlice      (bool v);
    void SetGizmoMode   (int m);

    void MouseDown (int x, int y, int btn);
    void MouseMove (int x, int y);
    void MouseUp   (int x, int y, int btn);
    void MouseWheel(float delta);

    FnStatsUpdate      m_cbStats    = nullptr; void* m_cbStatsUser    = nullptr;
    FnTransformChanged m_cbTransform= nullptr; void* m_cbTransformUser= nullptr;
    FnObjectSelected   m_cbSelect   = nullptr; void* m_cbSelectUser   = nullptr;

private:
    std::unique_ptr<LBMSolver>  m_solver;
    std::unique_ptr<Voxelizer>  m_voxelizer;
    std::unique_ptr<Renderer>   m_renderer;

    std::vector<std::unique_ptr<SceneObject>> m_objects;
    SceneObject* m_selected = nullptr;

    bool  m_paused   = false;
    float m_frameMs  = 0.f;
    int   m_ticksSinceStats = 0;

    std::chrono::steady_clock::time_point m_lastTick;
    std::string m_shaderDir;

    SceneObject* FindObject(ObjectID id);
    const SceneObject* FindObject(ObjectID id) const;
    ObjectID RegisterObject(std::unique_ptr<SceneObject> obj);
    void PollVoxelizer();
    void FireStats();
    void SeedParticles(int count);
};
