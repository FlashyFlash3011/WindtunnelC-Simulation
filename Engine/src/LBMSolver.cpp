#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/glew.h>
#include "LBMSolver.h"
#include "GLHelpers.h"
#include <glm/glm.hpp>
#include <stdexcept>
#include <cmath>
#include <cstring>
#include <random>

// ── D3Q19 tables ──────────────────────────────────────────────────────────────
const glm::ivec3 LBMSolver::E[19] = {
    {0,0,0},
    {1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1},
    {1,1,0},{-1,1,0},{1,-1,0},{-1,-1,0},
    {1,0,1},{-1,0,1},{1,0,-1},{-1,0,-1},
    {0,1,1},{0,-1,1},{0,1,-1},{0,-1,-1}
};
const float LBMSolver::W[19] = {
    1.f/3.f,
    1.f/18.f,1.f/18.f,1.f/18.f,1.f/18.f,1.f/18.f,1.f/18.f,
    1.f/36.f,1.f/36.f,1.f/36.f,1.f/36.f,
    1.f/36.f,1.f/36.f,1.f/36.f,1.f/36.f,
    1.f/36.f,1.f/36.f,1.f/36.f,1.f/36.f
};
const int LBMSolver::OPP[19] = {0,2,1,4,3,6,5,10,9,8,7,14,13,12,11,18,17,16,15};

// ─────────────────────────────────────────────────────────────────────────────
LBMSolver::LBMSolver() = default;
LBMSolver::~LBMSolver() {
    GLuint bufs[] = { ssbo_fin, ssbo_fout, ssbo_macro, ssbo_flags,
                      ssbo_particles, ssbo_vorticity, ubo };
    glDeleteBuffers(7, bufs);
    GLuint progs[] = { m_progStream, m_progCollide, m_progVorticity, m_progAdvect };
    for (auto p : progs) if (p) glDeleteProgram(p);
}

bool LBMSolver::Init(int nx, int ny, int nz, const std::string& shaderDir) {
    m_nx=nx; m_ny=ny; m_nz=nz;
    int N = nx*ny*nz;

    ssbo_fin       = GLH::CreateSSBO((GLsizeiptr)N * Q * sizeof(float));
    ssbo_fout      = GLH::CreateSSBO((GLsizeiptr)N * Q * sizeof(float));
    ssbo_macro     = GLH::CreateSSBO((GLsizeiptr)N * 4 * sizeof(float));
    ssbo_flags     = GLH::CreateSSBO((GLsizeiptr)N * sizeof(uint32_t));
    ssbo_particles = GLH::CreateSSBO((GLsizeiptr)MAX_PARTICLES * 8 * sizeof(float));
    ssbo_vorticity = GLH::CreateSSBO((GLsizeiptr)N * sizeof(float));
    ubo            = GLH::CreateUBO(sizeof(LBMParams_UBO));

    LoadShaders(shaderDir);
    SetupBoundaryFlags();
    Reset();
    return true;
}

void LBMSolver::SetupBoundaryFlags() {
    m_flagsCPU.assign(m_nx*m_ny*m_nz, (uint32_t)VoxelFlag::FLUID);
    for (int z=0; z<m_nz; z++)
    for (int y=0; y<m_ny; y++) {
        m_flagsCPU[y*m_nx + z*m_nx*m_ny + 0]       = (uint32_t)VoxelFlag::INFLOW;
        m_flagsCPU[y*m_nx + z*m_nx*m_ny + m_nx-1]  = (uint32_t)VoxelFlag::OUTFLOW;
    }
    for (int z=0; z<m_nz; z++)
    for (int x=0; x<m_nx; x++) {
        m_flagsCPU[x + 0*m_nx           + z*m_nx*m_ny] = (uint32_t)VoxelFlag::WALL;
        m_flagsCPU[x + (m_ny-1)*m_nx    + z*m_nx*m_ny] = (uint32_t)VoxelFlag::WALL;
    }
    for (int y=0; y<m_ny; y++)
    for (int x=0; x<m_nx; x++) {
        m_flagsCPU[x + y*m_nx + 0*(m_nx*m_ny)]        = (uint32_t)VoxelFlag::WALL;
        m_flagsCPU[x + y*m_nx + (m_nz-1)*m_nx*m_ny]   = (uint32_t)VoxelFlag::WALL;
    }
    glNamedBufferData(ssbo_flags,
                      m_flagsCPU.size()*sizeof(uint32_t),
                      m_flagsCPU.data(), GL_DYNAMIC_DRAW);
}

float LBMSolver::Feq(int i, float rho, const glm::vec3& u) const {
    float eu = glm::dot(glm::vec3(E[i]), u);
    float u2 = glm::dot(u, u);
    return W[i] * rho * (1.f + 3.f*eu + 4.5f*eu*eu - 1.5f*u2);
}

void LBMSolver::FillEquilibrium(std::vector<float>& f) {
    int N = m_nx*m_ny*m_nz;
    f.resize(N * Q);
    for (int z=0; z<m_nz; z++)
    for (int y=0; y<m_ny; y++)
    for (int x=0; x<m_nx; x++) {
        int idx = x + y*m_nx + z*m_nx*m_ny;
        bool isInflow = (m_flagsCPU[idx] == (uint32_t)VoxelFlag::INFLOW);
        glm::vec3 u = isInflow ? glm::vec3(m_latticeU, 0, 0) : glm::vec3(0.f);
        float rho = 1.0f;
        for (int i=0; i<Q; i++)
            f[idx*Q+i] = Feq(i, rho, u);
    }
}

void LBMSolver::Reset() {
    m_step    = 0;
    m_simTime = 0.f;
    std::vector<float> f;
    FillEquilibrium(f);
    glNamedBufferData(ssbo_fin,  f.size()*sizeof(float), f.data(), GL_DYNAMIC_COPY);
    glNamedBufferData(ssbo_fout, f.size()*sizeof(float), f.data(), GL_DYNAMIC_COPY);

    // Seed particles
    std::mt19937 rng(42);
    std::uniform_real_distribution<float> dy(1.f, (float)(m_ny-1));
    std::uniform_real_distribution<float> dz(1.f, (float)(m_nz-1));
    std::vector<float> pdata(MAX_PARTICLES*8, 0.f);
    for (int i=0; i<MAX_PARTICLES; i++) {
        pdata[i*8+0] = 0.5f;
        pdata[i*8+1] = dy(rng);
        pdata[i*8+2] = dz(rng);
        pdata[i*8+3] = (float)i / MAX_PARTICLES * 5.f; // stagger ages
    }
    glNamedBufferData(ssbo_particles,
                      MAX_PARTICLES*8*sizeof(float), pdata.data(), GL_DYNAMIC_COPY);
}

void LBMSolver::LoadShaders(const std::string& dir) {
    m_progStream   = GLH::MakeCompute(dir + "lbm_streaming.comp");
    m_progCollide  = GLH::MakeCompute(dir + "lbm_collision.comp");
    m_progVorticity= GLH::MakeCompute(dir + "lbm_vorticity.comp");
    m_progAdvect   = GLH::MakeCompute(dir + "particle_advect.comp");
}

void LBMSolver::UpdateUBO() {
    LBMParams_UBO p{};
    p.grid_size[0] = m_nx; p.grid_size[1] = m_ny;
    p.grid_size[2] = m_nz; p.grid_size[3] = m_step;
    p.params[0]    = m_tau;
    p.params[1]    = 1.f / m_tau;
    p.inflow[0]    = m_latticeU; p.inflow[1] = 0; p.inflow[2] = 0; p.inflow[3] = 1.f;
    p.domain[0]    = DOMAIN_LX;  p.domain[1] = DOMAIN_LY; p.domain[2] = DOMAIN_LZ;
    glNamedBufferSubData(ubo, 0, sizeof(p), &p);
}

void LBMSolver::Dispatch3D(GLuint prog) {
    glUseProgram(prog);
    int gx = (m_nx+7)/8, gy = (m_ny+7)/8, gz = (m_nz+3)/4;
    glDispatchCompute(gx, gy, gz);
}

void LBMSolver::DispatchParticles() {
    glUseProgram(m_progAdvect);
    glUniform1i (glGetUniformLocation(m_progAdvect, "u_count"), MAX_PARTICLES);
    glUniform1f (glGetUniformLocation(m_progAdvect, "u_dt"),    1.0f);
    int groups = (MAX_PARTICLES + 255) / 256;
    glDispatchCompute(groups, 1, 1);
}

void LBMSolver::Step() {
    UpdateUBO();
    const GLuint barrier = GL_SHADER_STORAGE_BARRIER_BIT;

    glBindBufferBase(GL_UNIFORM_BUFFER, 0, ubo);

    // Bind SSBOs: fin=0, fout=1, macro=2, flags=3, particles=4, vorticity=5
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, ssbo_fin);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, ssbo_fout);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, ssbo_macro);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, ssbo_flags);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 4, ssbo_particles);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 5, ssbo_vorticity);

    // 1) Streaming: reads fin[0], writes fout[1]
    Dispatch3D(m_progStream);
    glMemoryBarrier(barrier);

    // 2) Collision: reads+writes fout[1] in-place, writes macro[2]
    Dispatch3D(m_progCollide);
    glMemoryBarrier(barrier);

    // 3) Vorticity
    Dispatch3D(m_progVorticity);
    glMemoryBarrier(barrier);

    // 4) Particle advection
    DispatchParticles();
    glMemoryBarrier(barrier);

    // Ping-pong: swap fin ↔ fout for next step
    std::swap(ssbo_fin, ssbo_fout);

    m_step++;
    m_simTime += 1.0f;  // in lattice time units
}

void LBMSolver::SetWindSpeed(float physU) {
    // Map physical m/s → lattice units (clamp for stability Ma < 0.3)
    float latticeU = physU / 100.f;
    m_latticeU = std::clamp(latticeU, 0.005f, 0.15f);
    // Adjust tau to maintain consistent Reynolds
    m_tau = 0.5f + m_latticeU * 0.5f / 0.01f;
    m_tau = std::clamp(m_tau, 0.51f, 1.99f);
}

void LBMSolver::SetTau(float tau) {
    m_tau = std::clamp(tau, 0.51f, 1.99f);
}

float LBMSolver::Reynolds(float refLen) const {
    float cs2 = 1.f/3.f;
    float nu   = cs2 * (m_tau - 0.5f);
    return (nu > 1e-10f) ? (m_latticeU * refLen / nu) : 0.f;
}

void LBMSolver::UploadFlags(const std::vector<uint32_t>& flags) {
    m_flagsCPU = flags;
    glNamedBufferData(ssbo_flags,
                      flags.size()*sizeof(uint32_t),
                      flags.data(), GL_DYNAMIC_DRAW);
}

void LBMSolver::ApplyFlagDiff(const std::vector<std::pair<int,uint32_t>>& changes) {
    if (changes.empty()) return;

    auto prevFlags = m_flagsCPU;

    // Apply to CPU copy
    for (auto& [idx, flag] : changes)
        m_flagsCPU[idx] = flag;

    // Upload entire flag buffer (simpler and more reliable than sub-updates)
    glNamedBufferData(ssbo_flags,
                      m_flagsCPU.size()*sizeof(uint32_t),
                      m_flagsCPU.data(), GL_DYNAMIC_DRAW);

    RefillExposed(changes, prevFlags);
}

void LBMSolver::RefillExposed(const std::vector<std::pair<int,uint32_t>>& changes,
                                const std::vector<uint32_t>& prevFlags) {
    // For voxels transitioning from SOLID → FLUID, average their fluid neighbours
    std::vector<float> fdata(m_nx*m_ny*m_nz * Q);

    // Download current fin
    glGetNamedBufferSubData(ssbo_fin, 0, fdata.size()*sizeof(float), fdata.data());

    bool any = false;
    const int nx=m_nx, ny=m_ny, nz=m_nz;
    auto flat = [&](int x,int y,int z){ return x + y*nx + z*nx*ny; };

    for (auto& [idx, newFlag] : changes) {
        if (prevFlags[idx] == (uint32_t)VoxelFlag::SOLID &&
            newFlag         == (uint32_t)VoxelFlag::FLUID) {
            int z = idx / (nx*ny);
            int y = (idx / nx) % ny;
            int x = idx % nx;

            float avg[Q]={};
            int cnt = 0;
            for (int i=1; i<Q; i++) {
                int nx2=x+E[i].x, ny2=y+E[i].y, nz2=z+E[i].z;
                if (nx2<0||ny2<0||nz2<0||nx2>=nx||ny2>=ny||nz2>=nz) continue;
                int ni = flat(nx2,ny2,nz2);
                if (m_flagsCPU[ni] != (uint32_t)VoxelFlag::SOLID) {
                    for (int q=0; q<Q; q++) avg[q] += fdata[ni*Q+q];
                    cnt++;
                }
            }
            if (cnt > 0) {
                for (int q=0; q<Q; q++) fdata[idx*Q+q] = avg[q]/cnt;
            } else {
                // No fluid neighbours: init to equilibrium
                glm::vec3 u(m_latticeU,0,0);
                for (int q=0; q<Q; q++) fdata[idx*Q+q] = Feq(q, 1.f, u);
            }
            any = true;
        }
    }

    if (any) {
        glNamedBufferData(ssbo_fin,  fdata.size()*sizeof(float), fdata.data(), GL_DYNAMIC_COPY);
        glNamedBufferData(ssbo_fout, fdata.size()*sizeof(float), fdata.data(), GL_DYNAMIC_COPY);
    }
}
