#pragma once
#include "Types.h"
#include "SceneObject.h"
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <queue>
#include <unordered_map>

struct VoxelDiff {
    std::vector<std::pair<int, uint32_t>> changes; // (flat_index, new_flag)
    uint32_t objectId = INVALID_OBJECT;
};

class Voxelizer {
public:
    Voxelizer(int nx, int ny, int nz);
    ~Voxelizer();

    void Start();
    void Stop();

    // Mark an object dirty (enqueue re-voxelization)
    void Dirty(SceneObject* obj);

    // Remove all voxels owned by this object
    void Remove(uint32_t objId, VoxelDiff& outDiff);

    // Poll diffs from the main thread (non-blocking).  Returns true if data available.
    bool Poll(VoxelDiff& out);

    // Call once at start: initialise base flags (inflow/outflow/wall)
    void InitFlags(std::vector<uint32_t>& flags);

    int Nx() const { return m_nx; }
    int Ny() const { return m_ny; }
    int Nz() const { return m_nz; }

private:
    int m_nx, m_ny, m_nz;

    // Per-object solid bit-masks (for diffing)
    std::unordered_map<uint32_t, std::vector<bool>> m_masks;

    std::thread              m_thread;
    std::atomic<bool>        m_running{false};

    std::mutex               m_inMtx;
    std::condition_variable  m_cv;
    std::queue<SceneObject*> m_queue;

    std::mutex               m_outMtx;
    std::queue<VoxelDiff>    m_diffs;

    void ThreadMain();
    void Voxelize(SceneObject* obj);

    bool RayTri(const glm::vec3& ro, const glm::vec3& rd,
                const Triangle& tri, float& t);

    glm::vec3 VoxelCenter(int x, int y, int z) const;
    int Flat(int x, int y, int z) const { return x + y*m_nx + z*m_nx*m_ny; }
};
