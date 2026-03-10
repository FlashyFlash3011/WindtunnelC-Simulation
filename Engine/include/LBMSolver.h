#pragma once
#include "Types.h"
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include <utility>

class LBMSolver {
public:
    LBMSolver();
    ~LBMSolver();

    bool Init(int nx, int ny, int nz, const std::string& shaderDir);
    void Reset();
    void Step();

    void SetWindSpeed(float physU);   // physical m/s  → converted to lattice
    void SetTau(float tau);           // directly set relaxation time

    // Apply flag changes (from voxelizer)
    void ApplyFlagDiff(const std::vector<std::pair<int,uint32_t>>& changes);
    void UploadFlags(const std::vector<uint32_t>& flags);

    // Public SSBOs so Renderer can bind them for visualisation
    GLuint ssbo_fin       = 0;
    GLuint ssbo_fout      = 0;
    GLuint ssbo_macro     = 0;   // vec4[Nx*Ny*Nz]: xyz=vel, w=density
    GLuint ssbo_flags     = 0;
    GLuint ssbo_particles = 0;   // vec4 pairs: pos+age, vel+pad
    GLuint ssbo_vorticity = 0;
    GLuint ubo            = 0;

    int   Nx() const { return m_nx; }
    int   Ny() const { return m_ny; }
    int   Nz() const { return m_nz; }
    int   StepCount() const { return m_step; }
    float SimTime()   const { return m_simTime; }
    float GetTau()    const { return m_tau; }
    float GetLatticeU()const{ return m_latticeU; }
    float Reynolds(float refLen) const;

private:
    int   m_nx=0, m_ny=0, m_nz=0;
    int   m_step=0;
    float m_simTime=0.f;
    float m_tau=0.6f;
    float m_latticeU=0.05f;

    GLuint m_progStream=0, m_progCollide=0, m_progVorticity=0, m_progAdvect=0;

    // CPU copy of flags for diff/refill
    std::vector<uint32_t> m_flagsCPU;

    void LoadShaders(const std::string& dir);
    void UpdateUBO();
    void Dispatch3D(GLuint prog);
    void DispatchParticles();
    void SetupBoundaryFlags();
    void FillEquilibrium(std::vector<float>& f);
    void RefillExposed(const std::vector<std::pair<int,uint32_t>>& changes,
                       const std::vector<uint32_t>& prevFlags);

    float Feq(int i, float rho, const glm::vec3& u) const;

    static const glm::ivec3 E[19];
    static const float      W[19];
    static const int        OPP[19];
};
