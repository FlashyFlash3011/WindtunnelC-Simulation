#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/glew.h>
#include "Engine.h"
#include "GLHelpers.h"
#include "SceneObject.h"
#include "MeshLoader.h"
#include <glm/gtc/type_ptr.hpp>
#include <stdexcept>
#include <algorithm>

using clk = std::chrono::steady_clock;

Engine::Engine(HWND hwnd, int w, int h) {
    m_shaderDir = GLH::ExeDir() + "/Shaders/";
    m_lastTick  = clk::now();

    m_renderer  = std::make_unique<Renderer>();
    if (!m_renderer->Init(hwnd, w, h, m_shaderDir))
        throw std::runtime_error("Renderer init failed");

    m_solver    = std::make_unique<LBMSolver>();
    m_solver->Init(DEFAULT_NX, DEFAULT_NY, DEFAULT_NZ, m_shaderDir);

    m_voxelizer = std::make_unique<Voxelizer>(DEFAULT_NX, DEFAULT_NY, DEFAULT_NZ);
    m_voxelizer->Start();
}

Engine::~Engine() {
    m_voxelizer->Stop();
}

void Engine::Resize(int w, int h) { m_renderer->Resize(w,h); }

void Engine::Tick() {
    auto now = clk::now();
    float dt = std::chrono::duration<float>(now - m_lastTick).count();
    m_lastTick = now;

    if (!m_paused) {
        PollVoxelizer();
        m_solver->Step();
    }

    std::vector<SceneObject*> rawObjs;
    rawObjs.reserve(m_objects.size());
    for (auto& o : m_objects) rawObjs.push_back(o.get());

    m_renderer->Render(m_solver.get(), rawObjs, m_selected);

    m_frameMs = dt * 1000.f;

    if (++m_ticksSinceStats >= 30) {
        m_ticksSinceStats = 0;
        FireStats();
    }
}

void Engine::FireStats() {
    if (!m_cbStats) return;
    float re = m_solver->Reynolds((float)DEFAULT_NY * 0.5f);
    m_cbStats(m_solver->StepCount(), m_solver->SimTime(), re, m_frameMs, m_cbStatsUser);
}

void Engine::PollVoxelizer() {
    VoxelDiff diff;
    while (m_voxelizer->Poll(diff)) {
        m_solver->ApplyFlagDiff(diff.changes);
    }
}

void Engine::SetWindSpeed(float physU) { m_solver->SetWindSpeed(physU); }
void Engine::SetViscosity(float visc)  { m_solver->SetTau(visc); }
void Engine::Play()  { m_paused = false; }
void Engine::Pause() { m_paused = true;  }
void Engine::Reset() { m_paused = false; m_solver->Reset(); }

int   Engine::GetStepCount() const { return m_solver->StepCount(); }
float Engine::GetReynolds()  const { return m_solver->Reynolds((float)DEFAULT_NY*0.5f); }
float Engine::GetSimTime()   const { return m_solver->SimTime(); }

// ── Object helpers ─────────────────────────────────────────────────────────────
SceneObject* Engine::FindObject(ObjectID id) {
    for (auto& o : m_objects) if (o->id == id) return o.get();
    return nullptr;
}
const SceneObject* Engine::FindObject(ObjectID id) const {
    for (auto& o : m_objects) if (o->id == id) return o.get();
    return nullptr;
}

ObjectID Engine::RegisterObject(std::unique_ptr<SceneObject> obj) {
    ObjectID id = obj->id;
    m_voxelizer->Dirty(obj.get());
    m_objects.push_back(std::move(obj));
    return id;
}

ObjectID Engine::AddSphere(float cx, float cy, float cz, float r) {
    auto obj        = std::make_unique<SceneObject>();
    obj->id         = SceneObject::NextID();
    obj->type       = ObjectType::SPHERE;
    obj->name       = "Sphere";
    obj->sphereRadius = r;
    // Transform: place center at (cx,cy,cz) in world space
    obj->transform  = glm::translate(glm::mat4(1.f), {cx,cy,cz});

    // Build render mesh
    std::vector<Vertex> verts; std::vector<uint32_t> idx;
    SceneObject::MakeSphere(r, 16, 32, verts, idx);
    obj->renderMesh.Upload(verts, idx);

    return RegisterObject(std::move(obj));
}

ObjectID Engine::AddBox(float cx, float cy, float cz, float sx, float sy, float sz) {
    auto obj       = std::make_unique<SceneObject>();
    obj->id        = SceneObject::NextID();
    obj->type      = ObjectType::BOX;
    obj->name      = "Box";
    obj->boxHalfSize = {sx*0.5f, sy*0.5f, sz*0.5f};
    obj->transform = glm::translate(glm::mat4(1.f), {cx,cy,cz});

    std::vector<Vertex> verts; std::vector<uint32_t> idx;
    SceneObject::MakeBox(obj->boxHalfSize, verts, idx);
    obj->renderMesh.Upload(verts, idx);

    return RegisterObject(std::move(obj));
}

ObjectID Engine::LoadMesh(const char* path) {
    auto obj = std::make_unique<SceneObject>();
    obj->id   = SceneObject::NextID();
    obj->type = ObjectType::MESH;
    obj->name = std::string(path).substr(
        std::string(path).find_last_of("/\\")+1);

    if (!MeshLoader::Load(path, obj.get())) return INVALID_OBJECT;

    // Center object in tunnel
    obj->transform = glm::translate(glm::mat4(1.f),
        {DOMAIN_LX*0.5f, DOMAIN_LY*0.5f, DOMAIN_LZ*0.5f});

    return RegisterObject(std::move(obj));
}

void Engine::RemoveObject(ObjectID id) {
    VoxelDiff diff;
    m_voxelizer->Remove(id, diff);
    m_solver->ApplyFlagDiff(diff.changes);

    if (m_selected && m_selected->id == id) m_selected = nullptr;
    m_objects.erase(std::remove_if(m_objects.begin(), m_objects.end(),
        [id](const std::unique_ptr<SceneObject>& o){ return o->id==id; }),
        m_objects.end());
}

void Engine::SetObjectTransform(ObjectID id, const float* mat4) {
    auto* obj = FindObject(id);
    if (!obj) return;
    obj->transform = glm::make_mat4(mat4);
    m_voxelizer->Dirty(obj);
    // Notify C# if driven by gizmo (not user; gizmo calls this back)
}

void Engine::GetObjectTransform(ObjectID id, float* mat4) const {
    auto* obj = FindObject(id);
    if (!obj) { std::fill(mat4, mat4+16, 0.f); mat4[0]=mat4[5]=mat4[10]=mat4[15]=1.f; return; }
    const float* p = glm::value_ptr(obj->transform);
    std::copy(p, p+16, mat4);
}

void Engine::SetObjectSelected(ObjectID id, bool sel) {
    for (auto& o : m_objects) o->selected = false;
    auto* obj = FindObject(id);
    if (obj) { obj->selected = sel; m_selected = sel ? obj : nullptr; }
}

const char* Engine::GetObjectName(ObjectID id) const {
    auto* obj = FindObject(id);
    return obj ? obj->name.c_str() : "";
}

void Engine::SetSliceAxis   (int a)   { m_renderer->SetSliceAxis(a); }
void Engine::SetSlicePos    (float p) { m_renderer->SetSlicePos(p); }
void Engine::SetActiveField (int f)   { m_renderer->SetActiveField(f); }
void Engine::SetParticleCount(int n)  { m_renderer->SetParticleCount(n); }
void Engine::ShowParticles  (bool v)  { m_renderer->SetShowParticles(v); }
void Engine::ShowSlice      (bool v)  { m_renderer->SetShowSlice(v); }
void Engine::SetGizmoMode   (int m)   { m_renderer->SetGizmoMode((GizmoMode)m); }

void Engine::MouseDown(int x, int y, int btn) {
    // Try gizmo first (left click only)
    if (btn == 0 && m_selected) {
        int axis;
        if (m_renderer->GizmoHit(x, y, (GizmoMode)1, m_selected, axis))
            return;
    }
    m_renderer->OnMouseDown(x,y,btn);
}

void Engine::MouseMove(int x, int y) {
    glm::mat4 newT;
    if (m_renderer->GizmoDrag(x, y, m_selected, newT)) {
        if (m_selected) {
            m_selected->transform = newT;
            m_voxelizer->Dirty(m_selected);
            if (m_cbTransform)
                m_cbTransform(m_selected->id, glm::value_ptr(newT), m_cbTransformUser);
        }
        return;
    }
    m_renderer->OnMouseMove(x,y);
}

void Engine::MouseUp(int x, int y, int btn) {
    m_renderer->GizmoRelease();
    m_renderer->OnMouseUp(x,y,btn);
}

void Engine::MouseWheel(float delta) { m_renderer->OnScroll(delta); }
