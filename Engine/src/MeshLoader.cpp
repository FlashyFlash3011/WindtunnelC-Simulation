#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>

#include "MeshLoader.h"
#include "SceneObject.h"
#include <fstream>
#include <vector>
#include <cstring>
#include <algorithm>
#include <glm/glm.hpp>

namespace MeshLoader {

static void NormalizeAndCenter(std::vector<Vertex>& verts,
                               std::vector<Triangle>& tris,
                               glm::vec3& outMin, glm::vec3& outMax) {
    if (verts.empty()) return;
    glm::vec3 lo( 1e9f), hi(-1e9f);
    for (auto& v : verts) { lo = glm::min(lo, v.pos); hi = glm::max(hi, v.pos); }
    glm::vec3 cen = (lo+hi)*0.5f;
    float ext = glm::length(hi-lo) * 0.5f;
    if (ext < 1e-6f) ext = 1.f;
    // Scale to fit in 0.6 unit radius
    float scale = 0.3f / ext;
    for (auto& v : verts) v.pos = (v.pos - cen) * scale;
    for (auto& tri : tris)
        for (int k=0; k<3; k++) tri.v[k] = (tri.v[k] - cen) * scale;
    outMin = (lo - cen) * scale;
    outMax = (hi - cen) * scale;
}

bool Load(const std::string& path, SceneObject* obj) {
    // Determine format
    bool isSTL = path.size() >= 4 &&
                 (path.substr(path.size()-4) == ".stl" ||
                  path.substr(path.size()-4) == ".STL");

    std::vector<Vertex>   verts;
    std::vector<uint32_t> indices;
    std::vector<Triangle> tris;

    if (!isSTL) {
        // --- OBJ ---
        tinyobj::attrib_t attrib;
        std::vector<tinyobj::shape_t> shapes;
        std::vector<tinyobj::material_t> mats;
        std::string warn, err;
        std::string basedir = path.substr(0, path.find_last_of("\\/") + 1);
        if (!tinyobj::LoadObj(&attrib, &shapes, &mats, &warn, &err,
                              path.c_str(), basedir.c_str())) return false;

        for (auto& shape : shapes) {
            size_t idx_off = 0;
            for (size_t f = 0; f < shape.mesh.num_face_vertices.size(); f++) {
                int fv = shape.mesh.num_face_vertices[f];
                if (fv < 3) { idx_off += fv; continue; }

                // Triangulate fan
                for (int tri_i = 0; tri_i < fv-2; tri_i++) {
                    uint32_t base_idx = (uint32_t)verts.size();
                    Triangle tri;
                    for (int k : {0, tri_i+1, tri_i+2}) {
                        tinyobj::index_t id = shape.mesh.indices[idx_off + k];
                        glm::vec3 pos{
                            attrib.vertices[3*id.vertex_index+0],
                            attrib.vertices[3*id.vertex_index+1],
                            attrib.vertices[3*id.vertex_index+2]
                        };
                        glm::vec3 norm{0.f};
                        if (id.normal_index >= 0)
                            norm = { attrib.normals[3*id.normal_index+0],
                                     attrib.normals[3*id.normal_index+1],
                                     attrib.normals[3*id.normal_index+2] };
                        tri.v[k==0?0:(k==tri_i+1?1:2)] = pos;
                        verts.push_back({pos, norm});
                        indices.push_back(base_idx + (uint32_t)(k==0?0:(k==tri_i+1?1:2)));
                    }
                    // Compute face normal if missing
                    if (glm::length(verts[base_idx].normal) < 0.01f) {
                        glm::vec3 fn = glm::normalize(
                            glm::cross(verts[base_idx+1].pos - verts[base_idx].pos,
                                       verts[base_idx+2].pos - verts[base_idx].pos));
                        verts[base_idx].normal = fn;
                        verts[base_idx+1].normal = fn;
                        verts[base_idx+2].normal = fn;
                    }
                    tris.push_back(tri);
                }
                idx_off += fv;
            }
        }
    } else {
        // --- Binary STL ---
        std::ifstream f(path, std::ios::binary);
        if (!f) return false;
        char header[80]; f.read(header, 80);
        uint32_t count = 0;
        f.read((char*)&count, 4);
        if (!f || count == 0) return false;

        for (uint32_t i = 0; i < count; i++) {
            float nx,ny,nz, ax,ay,az, bx,by,bz, cx,cy,cz;
            uint16_t attr;
            f.read((char*)&nx,4); f.read((char*)&ny,4); f.read((char*)&nz,4);
            f.read((char*)&ax,4); f.read((char*)&ay,4); f.read((char*)&az,4);
            f.read((char*)&bx,4); f.read((char*)&by,4); f.read((char*)&bz,4);
            f.read((char*)&cx,4); f.read((char*)&cy,4); f.read((char*)&cz,4);
            f.read((char*)&attr, 2);
            glm::vec3 norm{nx,ny,nz};
            if (glm::length(norm) < 0.01f) {
                glm::vec3 a{ax,ay,az}, b{bx,by,bz}, c{cx,cy,cz};
                norm = glm::normalize(glm::cross(b-a, c-a));
            }
            uint32_t base = (uint32_t)verts.size();
            verts.push_back({{ax,ay,az}, norm});
            verts.push_back({{bx,by,bz}, norm});
            verts.push_back({{cx,cy,cz}, norm});
            indices.push_back(base); indices.push_back(base+1); indices.push_back(base+2);
            Triangle tri; tri.v[0]={ax,ay,az}; tri.v[1]={bx,by,bz}; tri.v[2]={cx,cy,cz};
            tris.push_back(tri);
        }
    }

    if (verts.empty()) return false;

    glm::vec3 lo, hi;
    NormalizeAndCenter(verts, tris, lo, hi);

    obj->triangles = std::move(tris);
    obj->aabbMin   = lo;
    obj->aabbMax   = hi;
    obj->renderMesh.Upload(verts, indices);

    return true;
}

} // namespace MeshLoader
