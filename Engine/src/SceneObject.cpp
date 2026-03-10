#include "SceneObject.h"
#include <GL/glew.h>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

uint32_t SceneObject::s_nextId = 1;

// ── RenderMesh ─────────────────────────────────────────────────────────────────
void RenderMesh::Upload(const std::vector<Vertex>& verts, const std::vector<uint32_t>& idx) {
    Destroy();
    indexCount = (int)idx.size();

    glCreateVertexArrays(1, &vao);
    glCreateBuffers(1, &vbo);
    glCreateBuffers(1, &ebo);

    glNamedBufferData(vbo, verts.size() * sizeof(Vertex), verts.data(), GL_STATIC_DRAW);
    glNamedBufferData(ebo, idx.size()   * sizeof(uint32_t), idx.data(),  GL_STATIC_DRAW);

    glVertexArrayVertexBuffer (vao, 0, vbo, 0, sizeof(Vertex));
    glVertexArrayElementBuffer(vao, ebo);

    // attrib 0: position (vec3 at offset 0)
    glEnableVertexArrayAttrib (vao, 0);
    glVertexArrayAttribFormat (vao, 0, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, pos));
    glVertexArrayAttribBinding(vao, 0, 0);

    // attrib 1: normal (vec3 at offset 12)
    glEnableVertexArrayAttrib (vao, 1);
    glVertexArrayAttribFormat (vao, 1, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, normal));
    glVertexArrayAttribBinding(vao, 1, 0);
}

void RenderMesh::Destroy() {
    if (ebo) { glDeleteBuffers(1, &ebo); ebo=0; }
    if (vbo) { glDeleteBuffers(1, &vbo); vbo=0; }
    if (vao) { glDeleteVertexArrays(1, &vao); vao=0; }
    indexCount = 0;
}

// ── SceneObject ────────────────────────────────────────────────────────────────
void SceneObject::UpdateAABB() {
    if (!triangles.empty()) {
        aabbMin = glm::vec3( 1e9f);
        aabbMax = glm::vec3(-1e9f);
        for (auto& tri : triangles)
            for (int k=0; k<3; k++) {
                auto wp = glm::vec3(transform * glm::vec4(tri.v[k], 1.f));
                aabbMin = glm::min(aabbMin, wp);
                aabbMax = glm::max(aabbMax, wp);
            }
    } else {
        // Primitive AABB in world space
        glm::vec3 c = glm::vec3(transform[3]);
        float r = sphereRadius;
        aabbMin = c - glm::vec3(r);
        aabbMax = c + glm::vec3(r);
    }
}

// ── Mesh generators ────────────────────────────────────────────────────────────
void SceneObject::MakeSphere(float r, int rings, int sectors,
                              std::vector<Vertex>& verts, std::vector<uint32_t>& idx) {
    const float PI = 3.14159265358979f;
    for (int ri = 0; ri <= rings; ri++) {
        float phi   = PI * ri / rings;
        float y     = r * cosf(phi);
        float sinPhi= sinf(phi);
        for (int si = 0; si <= sectors; si++) {
            float theta  = 2*PI * si / sectors;
            float x      = r * sinPhi * cosf(theta);
            float z      = r * sinPhi * sinf(theta);
            glm::vec3 pos{x,y,z};
            verts.push_back({pos, glm::normalize(pos)});
        }
    }
    for (int ri = 0; ri < rings; ri++)
    for (int si = 0; si < sectors; si++) {
        uint32_t a = ri*(sectors+1)+si, b=a+1, c=a+(sectors+1), d=c+1;
        idx.push_back(a); idx.push_back(b); idx.push_back(c);
        idx.push_back(b); idx.push_back(d); idx.push_back(c);
    }
}

void SceneObject::MakeBox(const glm::vec3& h,
                          std::vector<Vertex>& verts, std::vector<uint32_t>& idx) {
    struct Face { glm::vec3 norm; int ax, ay, az; float sx, sy, sz; };
    const Face faces[6] = {
        { { 1,0,0}, 2,1,0,  1, 1, 1},
        { {-1,0,0}, 2,1,0, -1, 1,-1},
        { { 0,1,0}, 0,2,1,  1, 1, 1},
        { { 0,-1,0}, 0,2,1, 1,-1, 1},
        { { 0,0, 1}, 0,1,2,  1, 1, 1},
        { { 0,0,-1}, 0,1,2, -1, 1,-1}
    };
    float hv[3] = {h.x, h.y, h.z};
    uint32_t base = 0;
    for (auto& f : faces) {
        for (int dy : {-1,1})
        for (int dx : {-1,1}) {
            glm::vec3 p{0.f};
            float q[3];
            q[f.ax] = dx * hv[f.ax] * f.sx;
            q[f.ay] = dy * hv[f.ay] * f.sy;
            q[f.az] = hv[f.az] * f.sz;
            p = {q[0], q[1], q[2]};
            verts.push_back({p, f.norm});
        }
        idx.push_back(base);   idx.push_back(base+1); idx.push_back(base+2);
        idx.push_back(base+1); idx.push_back(base+3); idx.push_back(base+2);
        base += 4;
    }
}
