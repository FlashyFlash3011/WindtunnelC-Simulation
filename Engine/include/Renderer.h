#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>
#include <string>
#include "Camera.h"
#include "SceneObject.h"
#include "Types.h"

class LBMSolver;

class Renderer {
public:
    Renderer();
    ~Renderer();

    bool Init(HWND hwnd, int w, int h, const std::string& shaderDir);
    void Resize(int w, int h);
    void Render(LBMSolver* solver,
                const std::vector<SceneObject*>& objects,
                SceneObject* selected);
    void Shutdown();

    Camera& GetCamera() { return m_cam; }

    // Input
    void OnMouseDown(int x, int y, int btn);
    void OnMouseMove(int x, int y);
    void OnMouseUp  (int x, int y, int btn);
    void OnScroll   (float d);

    // Gizmo hit-test + drag
    bool GizmoHit  (int x, int y, GizmoMode mode, SceneObject* obj, int& axis);
    bool GizmoDrag (int x, int y, SceneObject* obj, glm::mat4& outT);
    void GizmoRelease();

    // Vis settings
    void SetSliceAxis   (int a)   { m_sliceAxis=a; }
    void SetSlicePos    (float p) { m_slicePos=p; }
    void SetActiveField (int f)   { m_field=f; }
    void SetShowParticles(bool v) { m_showP=v; }
    void SetShowSlice   (bool v)  { m_showS=v; }
    void SetGizmoMode   (GizmoMode m){ m_gizmo=m; }
    void SetParticleCount(int n) { m_partCount=n; }

    HDC   DC() const { return m_hdc; }
    HGLRC RC() const { return m_hrc; }

private:
    HWND  m_hwnd=nullptr;
    HDC   m_hdc =nullptr;
    HGLRC m_hrc =nullptr;
    int   m_w=0, m_h=0;

    Camera m_cam;

    // Programs
    GLuint m_pSolid=0, m_pSlice=0, m_pParticle=0, m_pGizmo=0, m_pTunnel=0;

    // Geometry
    GLuint m_tunnelVAO=0, m_tunnelVBO=0;
    GLuint m_sliceVAO=0, m_sliceVBO=0;
    GLuint m_partVAO=0;
    GLuint m_gizmoVAO=0, m_gizmoVBO=0;
    uint32_t m_tunnelVtxCount=0;
    uint32_t m_gizmoVtxCount=0;

    GLuint m_colormapTex=0;

    // Vis state
    int      m_sliceAxis=0;
    float    m_slicePos=0.5f;
    int      m_field=0;
    bool     m_showP=true, m_showS=false;
    GizmoMode m_gizmo=GizmoMode::TRANSLATE;
    int      m_partCount=5000;

    // Gizmo drag
    bool      m_gizmoDragging=false;
    int       m_gizmoAxis=-1;
    glm::vec2 m_gizmoDragStart{};
    glm::vec3 m_gizmoObjOrigin{};

    // Tunnel domain
    int m_nx=0, m_ny=0, m_nz=0;

    void LoadShaders(const std::string& dir);
    void BuildTunnel();
    void BuildSliceQuad();
    void BuildGizmo();
    void BuildColormap();

    void DrawTunnel (const glm::mat4& vp);
    void DrawObjects(const std::vector<SceneObject*>& objs, SceneObject* sel,
                     const glm::mat4& vp, const glm::mat4& view, const glm::mat4& proj);
    void DrawSlice  (LBMSolver* solver, const glm::mat4& vp);
    void DrawParticles(LBMSolver* solver, const glm::mat4& vp);
    void DrawGizmo  (SceneObject* sel, const glm::mat4& vp);
};
