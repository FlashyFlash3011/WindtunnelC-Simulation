#include "Voxelizer.h"
#include "Types.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

Voxelizer::Voxelizer(int nx, int ny, int nz)
    : m_nx(nx), m_ny(ny), m_nz(nz) {}

Voxelizer::~Voxelizer() { Stop(); }

void Voxelizer::Start() {
    m_running = true;
    m_thread  = std::thread(&Voxelizer::ThreadMain, this);
}

void Voxelizer::Stop() {
    if (m_running) {
        m_running = false;
        m_cv.notify_all();
        if (m_thread.joinable()) m_thread.join();
    }
}

void Voxelizer::InitFlags(std::vector<uint32_t>& flags) {
    flags.assign(m_nx * m_ny * m_nz, (uint32_t)VoxelFlag::FLUID);
    for (int z=0; z<m_nz; z++)
    for (int y=0; y<m_ny; y++) {
        // Inflow (x=0)
        flags[Flat(0, y, z)] = (uint32_t)VoxelFlag::INFLOW;
        // Outflow (x=Nx-1)
        flags[Flat(m_nx-1, y, z)] = (uint32_t)VoxelFlag::OUTFLOW;
    }
    for (int z=0; z<m_nz; z++)
    for (int x=0; x<m_nx; x++) {
        flags[Flat(x, 0,      z)] = (uint32_t)VoxelFlag::WALL;
        flags[Flat(x, m_ny-1, z)] = (uint32_t)VoxelFlag::WALL;
    }
    for (int y=0; y<m_ny; y++)
    for (int x=0; x<m_nx; x++) {
        flags[Flat(x, y, 0)]      = (uint32_t)VoxelFlag::WALL;
        flags[Flat(x, y, m_nz-1)]= (uint32_t)VoxelFlag::WALL;
    }
}

void Voxelizer::Dirty(SceneObject* obj) {
    std::unique_lock<std::mutex> lk(m_inMtx);
    m_queue.push(obj);
    m_cv.notify_one();
}

void Voxelizer::Remove(uint32_t objId, VoxelDiff& outDiff) {
    outDiff.objectId = objId;
    auto it = m_masks.find(objId);
    if (it == m_masks.end()) return;
    auto& mask = it->second;
    for (int i=0; i<(int)mask.size(); i++) {
        if (mask[i])
            outDiff.changes.emplace_back(i, (uint32_t)VoxelFlag::FLUID);
    }
    m_masks.erase(it);
}

bool Voxelizer::Poll(VoxelDiff& out) {
    std::unique_lock<std::mutex> lk(m_outMtx);
    if (m_diffs.empty()) return false;
    out = std::move(m_diffs.front());
    m_diffs.pop();
    return true;
}

void Voxelizer::ThreadMain() {
    while (m_running) {
        SceneObject* obj = nullptr;
        {
            std::unique_lock<std::mutex> lk(m_inMtx);
            m_cv.wait(lk, [this]{ return !m_queue.empty() || !m_running; });
            if (!m_running) break;
            obj = m_queue.front();
            m_queue.pop();
        }
        if (obj) Voxelize(obj);
    }
}

glm::vec3 Voxelizer::VoxelCenter(int x, int y, int z) const {
    return {
        (x + 0.5f) / m_nx * DOMAIN_LX,
        (y + 0.5f) / m_ny * DOMAIN_LY,
        (z + 0.5f) / m_nz * DOMAIN_LZ
    };
}

bool Voxelizer::RayTri(const glm::vec3& ro, const glm::vec3& rd,
                        const Triangle& tri, float& t) {
    const float EPS = 1e-7f;
    glm::vec3 e1 = tri.v[1] - tri.v[0];
    glm::vec3 e2 = tri.v[2] - tri.v[0];
    glm::vec3 h  = glm::cross(rd, e2);
    float a = glm::dot(e1, h);
    if (std::abs(a) < EPS) return false;
    float inv = 1.0f / a;
    glm::vec3 s = ro - tri.v[0];
    float u = inv * glm::dot(s, h);
    if (u < 0.f || u > 1.f) return false;
    glm::vec3 q = glm::cross(s, e1);
    float v = inv * glm::dot(rd, q);
    if (v < 0.f || u+v > 1.f) return false;
    t = inv * glm::dot(e2, q);
    return t > EPS;
}

void Voxelizer::Voxelize(SceneObject* obj) {
    int total = m_nx * m_ny * m_nz;
    std::vector<bool> newMask(total, false);

    glm::mat4 invT = glm::inverse(obj->transform);

    if (obj->type == ObjectType::SPHERE) {
        float r2 = obj->sphereRadius * obj->sphereRadius;
        for (int z=0; z<m_nz; z++)
        for (int y=0; y<m_ny; y++)
        for (int x=0; x<m_nx; x++) {
            glm::vec4 lc = invT * glm::vec4(VoxelCenter(x,y,z), 1.f);
            float d2 = lc.x*lc.x + lc.y*lc.y + lc.z*lc.z;
            newMask[Flat(x,y,z)] = (d2 <= r2);
        }
    } else if (obj->type == ObjectType::BOX) {
        glm::vec3 h = obj->boxHalfSize;
        for (int z=0; z<m_nz; z++)
        for (int y=0; y<m_ny; y++)
        for (int x=0; x<m_nx; x++) {
            glm::vec4 lc = invT * glm::vec4(VoxelCenter(x,y,z), 1.f);
            newMask[Flat(x,y,z)] = (std::abs(lc.x)<=h.x &&
                                    std::abs(lc.y)<=h.y &&
                                    std::abs(lc.z)<=h.z);
        }
    } else {
        // Mesh: parity ray-casting in +X direction per (y,z) column
        if (obj->triangles.empty()) goto done;

        for (int z=1; z<m_nz-1; z++)
        for (int y=1; y<m_ny-1; y++) {
            glm::vec3 ro = VoxelCenter(0, y, z);
            ro.x = 0.f; // start before domain
            glm::vec3 rd{1.f, 0.f, 0.f};

            std::vector<float> ts;
            for (auto& tri : obj->triangles) {
                float t;
                if (RayTri(ro, rd, tri, t) && t >= 0.f)
                    ts.push_back(t);
            }
            std::sort(ts.begin(), ts.end());

            int parity = 0;
            int ti     = 0;
            for (int x=0; x<m_nx; x++) {
                float cx = VoxelCenter(x, y, z).x;
                while (ti < (int)ts.size() && ts[ti] < cx) { parity++; ti++; }
                newMask[Flat(x,y,z)] = (parity & 1) != 0;
            }
        }
    }

    done:
    // Compute diff
    VoxelDiff diff;
    diff.objectId = obj->id;

    auto& oldMask = m_masks[obj->id];
    if (oldMask.empty()) oldMask.assign(total, false);

    for (int i=0; i<total; i++) {
        if (newMask[i] != oldMask[i]) {
            uint32_t flag = newMask[i]
                          ? (uint32_t)VoxelFlag::SOLID
                          : (uint32_t)VoxelFlag::FLUID;
            diff.changes.emplace_back(i, flag);
        }
    }
    oldMask = std::move(newMask);

    std::unique_lock<std::mutex> lk(m_outMtx);
    m_diffs.push(std::move(diff));
}
