#pragma once
#include "Types.h"
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <string>
#include <vector>
#include <cstdint>

struct Vertex {
    glm::vec3 pos;
    glm::vec3 normal;
};

struct Triangle {
    glm::vec3 v[3];
};

struct RenderMesh {
    GLuint vao = 0, vbo = 0, ebo = 0;
    int    indexCount = 0;
    void Upload(const std::vector<Vertex>& verts, const std::vector<uint32_t>& idx);
    void Destroy();
};

class SceneObject {
public:
    uint32_t    id   = 0;
    std::string name;
    ObjectType  type = ObjectType::SPHERE;
    glm::mat4   transform{1.f};
    RenderMesh  renderMesh;
    glm::vec3   color{0.25f, 0.55f, 1.0f};
    bool        selected = false;

    // Primitive params
    float     sphereRadius{0.2f};
    glm::vec3 boxHalfSize{0.15f};

    // For mesh voxelization
    std::vector<Triangle> triangles;
    glm::vec3 aabbMin{-1.f}, aabbMax{1.f};

    void UpdateAABB();

    // Mesh generators
    static void MakeSphere(float r, int rings, int sectors,
                           std::vector<Vertex>& verts, std::vector<uint32_t>& idx);
    static void MakeBox(const glm::vec3& half,
                        std::vector<Vertex>& verts, std::vector<uint32_t>& idx);

    static uint32_t s_nextId;
    static uint32_t NextID() { return s_nextId++; }
};
