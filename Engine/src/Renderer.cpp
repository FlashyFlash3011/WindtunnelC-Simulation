#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/glew.h>
#include "Renderer.h"
#include "LBMSolver.h"
#include "GLHelpers.h"
#include "Types.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cmath>
#include <vector>
#include <array>

Renderer::Renderer()  = default;
Renderer::~Renderer() { Shutdown(); }

bool Renderer::Init(HWND hwnd, int w, int h, const std::string& shaderDir) {
    m_hwnd = hwnd;
    m_w = w; m_h = h;

    if (!GLH::MakeGLContext(hwnd, m_hdc, m_hrc)) return false;

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_PROGRAM_POINT_SIZE);
    glClearColor(0.05f, 0.05f, 0.10f, 1.f);

    LoadShaders(shaderDir);
    return true;
}

void Renderer::LoadShaders(const std::string& dir) {
    auto d = dir;
    m_pSolid    = GLH::MakeRender(d+"solid.vert",  d+"solid.frag");
    m_pSlice    = GLH::MakeRender(d+"slice.vert",  d+"slice.frag");
    m_pParticle = GLH::MakeRender(d+"particle.vert", d+"particle.frag");
    m_pGizmo    = GLH::MakeRender(d+"gizmo.vert",  d+"gizmo.frag");
    m_pTunnel   = GLH::MakeRender(d+"tunnel.vert", d+"tunnel.frag");
}

void Renderer::Shutdown() {
    if (m_hrc) { wglMakeCurrent(nullptr,nullptr); wglDeleteContext(m_hrc); m_hrc=nullptr; }
    if (m_hdc && m_hwnd) { ReleaseDC(m_hwnd, m_hdc); m_hdc=nullptr; }
    for (auto p : {m_pSolid,m_pSlice,m_pParticle,m_pGizmo,m_pTunnel})
        if(p) glDeleteProgram(p);
    if (m_tunnelVAO) glDeleteVertexArrays(1,&m_tunnelVAO);
    if (m_tunnelVBO) glDeleteBuffers(1,&m_tunnelVBO);
    if (m_sliceVAO)  glDeleteVertexArrays(1,&m_sliceVAO);
    if (m_sliceVBO)  glDeleteBuffers(1,&m_sliceVBO);
    if (m_gizmoVAO)  glDeleteVertexArrays(1,&m_gizmoVAO);
    if (m_gizmoVBO)  glDeleteBuffers(1,&m_gizmoVBO);
    if (m_partVAO)   glDeleteVertexArrays(1,&m_partVAO);
    if (m_colormapTex) glDeleteTextures(1,&m_colormapTex);
}

void Renderer::Resize(int w, int h) {
    m_w=w; m_h=h;
    glViewport(0,0,w,h);
    m_cam.SetViewport(w,h);
}

// ── Geometry builders ──────────────────────────────────────────────────────────
void Renderer::BuildTunnel() {
    float lx = (float)m_nx, ly = (float)m_ny, lz = (float)m_nz;
    // Scale to world: divide by Nx * (DOMAIN_LX/Nx) etc.
    lx = DOMAIN_LX; ly = DOMAIN_LY; lz = DOMAIN_LZ;

    glm::vec3 corners[8] = {
        {0,0,0},{lx,0,0},{lx,ly,0},{0,ly,0},
        {0,0,lz},{lx,0,lz},{lx,ly,lz},{0,ly,lz}
    };
    // 12 edges → 24 verts
    static const int edges[12][2] = {
        {0,1},{1,2},{2,3},{3,0}, // front
        {4,5},{5,6},{6,7},{7,4}, // back
        {0,4},{1,5},{2,6},{3,7}  // sides
    };
    std::vector<glm::vec3> verts;
    for (auto& e : edges) { verts.push_back(corners[e[0]]); verts.push_back(corners[e[1]]); }
    m_tunnelVtxCount = (uint32_t)verts.size();

    glCreateVertexArrays(1,&m_tunnelVAO);
    glCreateBuffers(1,&m_tunnelVBO);
    glNamedBufferData(m_tunnelVBO, verts.size()*12, verts.data(), GL_STATIC_DRAW);
    glVertexArrayVertexBuffer(m_tunnelVAO,0,m_tunnelVBO,0,12);
    glEnableVertexArrayAttrib(m_tunnelVAO,0);
    glVertexArrayAttribFormat(m_tunnelVAO,0,3,GL_FLOAT,GL_FALSE,0);
    glVertexArrayAttribBinding(m_tunnelVAO,0,0);
}

void Renderer::BuildSliceQuad() {
    float quad[] = { -1,-1, 1,-1, -1,1, 1,-1, 1,1, -1,1 };
    glCreateVertexArrays(1,&m_sliceVAO);
    glCreateBuffers(1,&m_sliceVBO);
    glNamedBufferData(m_sliceVBO, sizeof(quad), quad, GL_STATIC_DRAW);
    glVertexArrayVertexBuffer(m_sliceVAO,0,m_sliceVBO,0,8);
    glEnableVertexArrayAttrib(m_sliceVAO,0);
    glVertexArrayAttribFormat(m_sliceVAO,0,2,GL_FLOAT,GL_FALSE,0);
    glVertexArrayAttribBinding(m_sliceVAO,0,0);
}

void Renderer::BuildGizmo() {
    // 3 arrows (shaft + tip) in axis colors: X=red, Y=green, Z=blue
    // Each arrow: line from origin + cone tip
    const float len  = 0.3f;   // arrow length (world units)
    const glm::vec3 axisColor[3] = {{1,0.2f,0.2f},{0.2f,1,0.2f},{0.2f,0.4f,1}};
    const glm::vec3 axisDir [3]  = {{1,0,0},{0,1,0},{0,0,1}};

    struct GizmoVert { glm::vec3 pos; glm::vec3 col; };
    std::vector<GizmoVert> verts;

    for (int a=0; a<3; a++) {
        glm::vec3 tip   = axisDir[a] * len;
        glm::vec3 base  = axisDir[a] * (len * 0.75f);
        glm::vec3 col   = axisColor[a];

        // Shaft: two points
        verts.push_back({glm::vec3(0),   col});
        verts.push_back({base,           col});
        // Cone tip (4 triangles around the tip)
        int N = 6;
        glm::vec3 perp = glm::normalize(glm::cross(axisDir[a],
                                        std::abs(axisDir[a].x)<0.9f?glm::vec3(1,0,0):glm::vec3(0,1,0)));
        float r = len * 0.04f;
        for (int i=0; i<N; i++) {
            float ang0 = (float)i     / N * 6.2832f;
            float ang1 = (float)(i+1) / N * 6.2832f;
            glm::mat4 rot0 = glm::rotate(glm::mat4(1.f), ang0, axisDir[a]);
            glm::mat4 rot1 = glm::rotate(glm::mat4(1.f), ang1, axisDir[a]);
            glm::vec3 p0   = base + glm::vec3(rot0 * glm::vec4(perp*r,0.f));
            glm::vec3 p1   = base + glm::vec3(rot1 * glm::vec4(perp*r,0.f));
            verts.push_back({tip, col}); verts.push_back({p0,col}); verts.push_back({p1,col});
        }
    }
    m_gizmoVtxCount = (uint32_t)verts.size();

    glCreateVertexArrays(1,&m_gizmoVAO);
    glCreateBuffers(1,&m_gizmoVBO);
    glNamedBufferData(m_gizmoVBO, verts.size()*sizeof(GizmoVert), verts.data(), GL_STATIC_DRAW);
    glVertexArrayVertexBuffer(m_gizmoVAO,0,m_gizmoVBO,0,sizeof(GizmoVert));
    glEnableVertexArrayAttrib(m_gizmoVAO,0);
    glVertexArrayAttribFormat(m_gizmoVAO,0,3,GL_FLOAT,GL_FALSE,0);
    glVertexArrayAttribBinding(m_gizmoVAO,0,0);
    glEnableVertexArrayAttrib(m_gizmoVAO,1);
    glVertexArrayAttribFormat(m_gizmoVAO,1,3,GL_FLOAT,GL_FALSE,12);
    glVertexArrayAttribBinding(m_gizmoVAO,1,0);

    // Empty VAO for particles (uses SSBO in vertex shader)
    glCreateVertexArrays(1,&m_partVAO);
}

void Renderer::BuildColormap() {
    // Turbo colormap 256 entries
    struct RGB { uint8_t r,g,b; };
    const std::array<glm::vec3,6> stops = {{
        {0.190f,0.072f,0.232f},
        {0.251f,0.398f,0.979f},
        {0.124f,0.733f,0.768f},
        {0.565f,0.928f,0.302f},
        {0.993f,0.496f,0.049f},
        {0.490f,0.013f,0.013f}
    }};
    std::vector<RGB> lut(256);
    for (int i=0; i<256; i++) {
        float t = i/255.f * 5.f;
        int   lo= std::min((int)t, 4);
        float f = t - lo;
        glm::vec3 c = glm::mix(stops[lo], stops[lo+1], f);
        lut[i] = { (uint8_t)(c.r*255), (uint8_t)(c.g*255), (uint8_t)(c.b*255) };
    }
    glCreateTextures(GL_TEXTURE_1D, 1, &m_colormapTex);
    glTextureStorage1D(m_colormapTex, 1, GL_RGB8, 256);
    glTextureSubImage1D(m_colormapTex, 0, 0, 256, GL_RGB, GL_UNSIGNED_BYTE, lut.data());
    glTextureParameteri(m_colormapTex, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTextureParameteri(m_colormapTex, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTextureParameteri(m_colormapTex, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
}

// ── Main render ─────────────────────────────────────────────────────────────────
void Renderer::Render(LBMSolver* solver,
                       const std::vector<SceneObject*>& objects,
                       SceneObject* selected) {
    if (!m_hrc) return;

    // Lazy build geometry once
    if (!m_tunnelVAO) {
        m_nx = solver->Nx(); m_ny = solver->Ny(); m_nz = solver->Nz();
        BuildTunnel();
        BuildSliceQuad();
        BuildGizmo();
        BuildColormap();
        m_cam.SetViewport(m_w, m_h);
        m_cam.SetTarget({DOMAIN_LX*0.5f, DOMAIN_LY*0.5f, DOMAIN_LZ*0.5f});
    }

    glViewport(0,0,m_w,m_h);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::mat4 view = m_cam.View();
    glm::mat4 proj = m_cam.Proj();
    glm::mat4 vp   = proj * view;

    DrawTunnel(vp);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    DrawObjects(objects, selected, vp, view, proj);

    if (m_showS) DrawSlice(solver, vp);

    if (m_showP) {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);  // additive for glow
        DrawParticles(solver, vp);
    }

    glDisable(GL_BLEND);

    if (selected && m_gizmo != GizmoMode::NONE)
        DrawGizmo(selected, vp);

    ::SwapBuffers(m_hdc);
}

void Renderer::DrawTunnel(const glm::mat4& vp) {
    glUseProgram(m_pTunnel);
    glUniformMatrix4fv(glGetUniformLocation(m_pTunnel,"u_vp"),1,GL_FALSE,glm::value_ptr(vp));
    glBindVertexArray(m_tunnelVAO);
    glLineWidth(1.0f);
    glDrawArrays(GL_LINES, 0, m_tunnelVtxCount);
}

void Renderer::DrawObjects(const std::vector<SceneObject*>& objs, SceneObject* sel,
                             const glm::mat4& vp, const glm::mat4& view, const glm::mat4& proj) {
    glUseProgram(m_pSolid);
    glm::vec3 lightPos{DOMAIN_LX*0.5f, DOMAIN_LY*3.f, DOMAIN_LZ*2.f};
    glm::vec3 camPos = m_cam.Position();
    glUniform3fv(glGetUniformLocation(m_pSolid,"u_light_pos"),1,glm::value_ptr(lightPos));
    glUniform3fv(glGetUniformLocation(m_pSolid,"u_cam_pos"),  1,glm::value_ptr(camPos));
    glUniform1f (glGetUniformLocation(m_pSolid,"u_alpha"), 0.85f);

    for (auto* obj : objs) {
        if (!obj->renderMesh.vao) continue;
        glm::mat3 normalMat = glm::transpose(glm::inverse(glm::mat3(obj->transform)));
        glm::mat4 mvp = vp * obj->transform;

        glUniformMatrix4fv(glGetUniformLocation(m_pSolid,"u_mvp"),       1,GL_FALSE,glm::value_ptr(mvp));
        glUniformMatrix4fv(glGetUniformLocation(m_pSolid,"u_model"),     1,GL_FALSE,glm::value_ptr(obj->transform));
        glUniformMatrix3fv(glGetUniformLocation(m_pSolid,"u_normal_mat"),1,GL_FALSE,glm::value_ptr(normalMat));
        glUniform3fv(glGetUniformLocation(m_pSolid,"u_color"),1,glm::value_ptr(obj->color));
        glUniform1i (glGetUniformLocation(m_pSolid,"u_selected"), (obj==sel)?1:0);

        glBindVertexArray(obj->renderMesh.vao);
        glDrawElements(GL_TRIANGLES, obj->renderMesh.indexCount, GL_UNSIGNED_INT, nullptr);
    }
}

void Renderer::DrawSlice(LBMSolver* solver, const glm::mat4& vp) {
    glUseProgram(m_pSlice);

    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, solver->ssbo_macro);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, solver->ssbo_flags);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 5, solver->ssbo_vorticity);
    glBindBufferBase(GL_UNIFORM_BUFFER,        0, solver->ubo);

    // Build slice model matrix
    float nx = (float)solver->Nx(), ny = (float)solver->Ny(), nz = (float)solver->Nz();
    float lx=DOMAIN_LX, ly=DOMAIN_LY, lz=DOMAIN_LZ;
    glm::mat4 model(1.f);
    float pos = m_slicePos;
    if (m_sliceAxis == 0) {     // X slice
        model = glm::translate(glm::mat4(1.f), {pos*lx, ly*0.5f, lz*0.5f});
        model = model * glm::mat4(glm::mat3({0,ly*0.5f,0},{0,0,lz*0.5f},{1,0,0}));
    } else if (m_sliceAxis == 1) { // Y slice
        model = glm::translate(glm::mat4(1.f), {lx*0.5f, pos*ly, lz*0.5f});
        model = model * glm::mat4(glm::mat3({lx*0.5f,0,0},{0,0,lz*0.5f},{0,1,0}));
    } else {                    // Z slice
        model = glm::translate(glm::mat4(1.f), {lx*0.5f, ly*0.5f, pos*lz});
        model = model * glm::mat4(glm::mat3({lx*0.5f,0,0},{0,ly*0.5f,0},{0,0,1}));
    }

    glUniformMatrix4fv(glGetUniformLocation(m_pSlice,"u_model"),1,GL_FALSE,glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(m_pSlice,"u_vp"),   1,GL_FALSE,glm::value_ptr(vp));
    glUniform1i(glGetUniformLocation(m_pSlice,"u_field"),  m_field);
    glUniform1f(glGetUniformLocation(m_pSlice,"u_min_val"),0.f);
    glUniform1f(glGetUniformLocation(m_pSlice,"u_max_val"),0.15f);

    glBindVertexArray(m_sliceVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

void Renderer::DrawParticles(LBMSolver* solver, const glm::mat4& vp) {
    glUseProgram(m_pParticle);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 4, solver->ssbo_particles);
    glBindBufferBase(GL_UNIFORM_BUFFER,        0, solver->ubo);

    glUniformMatrix4fv(glGetUniformLocation(m_pParticle,"u_mvp"),  1,GL_FALSE,glm::value_ptr(vp));
    glUniform1i       (glGetUniformLocation(m_pParticle,"u_count"), m_partCount);
    glUniform1f       (glGetUniformLocation(m_pParticle,"u_max_speed"), solver->GetLatticeU() * 1.5f);

    glBindVertexArray(m_partVAO);
    glDrawArrays(GL_POINTS, 0, m_partCount);
}

void Renderer::DrawGizmo(SceneObject* sel, const glm::mat4& vp) {
    if (!sel) return;
    glDisable(GL_DEPTH_TEST);
    glUseProgram(m_pGizmo);

    // Place gizmo at object world origin
    glm::vec3 origin = glm::vec3(sel->transform[3]);
    glm::mat4 model  = glm::translate(glm::mat4(1.f), origin);
    glm::mat4 mvp    = vp * model;

    glUniformMatrix4fv(glGetUniformLocation(m_pGizmo,"u_mvp"),1,GL_FALSE,glm::value_ptr(mvp));

    glBindVertexArray(m_gizmoVAO);
    // Lines (shafts)
    glLineWidth(2.0f);
    glDrawArrays(GL_LINES, 0, 6);    // 3 axes × 2 vertices
    // Triangles (cone tips) - rest of the buffer
    glDrawArrays(GL_TRIANGLES, 6, m_gizmoVtxCount - 6);

    glEnable(GL_DEPTH_TEST);
}

// ── Input ───────────────────────────────────────────────────────────────────────
void Renderer::OnMouseDown(int x, int y, int btn) { m_cam.OnMouseDown(x,y,btn); }
void Renderer::OnMouseMove(int x, int y)           { m_cam.OnMouseMove(x,y); }
void Renderer::OnMouseUp  (int x, int y, int btn) { m_cam.OnMouseUp(x,y,btn); }
void Renderer::OnScroll   (float d)               { m_cam.OnScroll(d); }

bool Renderer::GizmoHit(int x, int y, GizmoMode mode, SceneObject* obj, int& axis) {
    if (!obj || mode == GizmoMode::NONE) return false;
    // Simple axis pick via closest screen-projected arrow endpoint
    glm::vec3 origin = glm::vec3(obj->transform[3]);
    glm::mat4 vp     = m_cam.ViewProj();

    const glm::vec3 axisDir[3] = {{1,0,0},{0,1,0},{0,0,1}};
    float len = 0.3f;
    float bestDist = 20.f;
    axis = -1;

    for (int a=0; a<3; a++) {
        glm::vec3 tip4d = origin + axisDir[a]*len;
        glm::vec4 clip  = vp * glm::vec4(tip4d, 1.f);
        if (clip.w < 0.001f) continue;
        glm::vec2 ndc   = glm::vec2(clip) / clip.w;
        glm::vec2 screen= {(ndc.x*0.5f+0.5f)*m_w, (0.5f-ndc.y*0.5f)*m_h};
        float d = glm::length(screen - glm::vec2(x,y));
        if (d < bestDist) { bestDist = d; axis = a; }
    }

    if (axis >= 0 && bestDist < 18.f) {
        m_gizmoDragging  = true;
        m_gizmoAxis      = axis;
        m_gizmoDragStart = {(float)x,(float)y};
        m_gizmoObjOrigin = origin;
        return true;
    }
    return false;
}

bool Renderer::GizmoDrag(int x, int y, SceneObject* obj, glm::mat4& outT) {
    if (!m_gizmoDragging || m_gizmoAxis < 0 || !obj) return false;

    // Project mouse delta onto the screen-space projection of the gizmo axis
    const glm::vec3 axisDir[3] = {{1,0,0},{0,1,0},{0,0,1}};
    glm::vec3 axDir = axisDir[m_gizmoAxis];

    glm::vec3 origin = m_gizmoObjOrigin;
    glm::mat4 vp     = m_cam.ViewProj();

    // Project origin and origin+axis onto screen
    auto proj2d = [&](glm::vec3 wp) -> glm::vec2 {
        glm::vec4 c = vp * glm::vec4(wp,1.f);
        if (std::abs(c.w) < 1e-5f) return {0,0};
        glm::vec2 ndc = glm::vec2(c)/c.w;
        return {(ndc.x*0.5f+0.5f)*m_w, (0.5f-ndc.y*0.5f)*m_h};
    };

    glm::vec2 p0 = proj2d(origin);
    glm::vec2 p1 = proj2d(origin + axDir*0.3f);
    glm::vec2 axScreen = p1 - p0;
    float axLen = glm::length(axScreen);
    if (axLen < 0.001f) return false;
    glm::vec2 axNorm = axScreen / axLen;

    glm::vec2 mouse = {(float)x, (float)y};
    glm::vec2 prev  = m_gizmoDragStart;
    float delta     = glm::dot(mouse - prev, axNorm) * 0.01f;

    glm::vec3 newOrigin = origin + axDir * delta;
    outT = obj->transform;
    outT[3] = glm::vec4(newOrigin + (glm::vec3(obj->transform[3]) - origin), 1.f);
    m_gizmoDragStart = mouse;
    m_gizmoObjOrigin = newOrigin;
    return true;
}

void Renderer::GizmoRelease() {
    m_gizmoDragging = false;
    m_gizmoAxis     = -1;
}
