#pragma once
#include <cstdint>

// ── Grid constants ───────────────────────────────────────────────────────────
constexpr int DEFAULT_NX = 256;
constexpr int DEFAULT_NY = 64;
constexpr int DEFAULT_NZ = 64;
constexpr int Q          = 19;   // D3Q19
constexpr int MAX_PARTICLES = 50000;

// Domain world size (meters)
constexpr float DOMAIN_LX = 4.0f;
constexpr float DOMAIN_LY = 1.0f;
constexpr float DOMAIN_LZ = 1.0f;

// ── Voxel flags ──────────────────────────────────────────────────────────────
enum class VoxelFlag : uint32_t {
    FLUID   = 0,
    SOLID   = 1,
    INFLOW  = 2,
    OUTFLOW = 3,
    WALL    = 4
};

// ── Scene object types ───────────────────────────────────────────────────────
enum class ObjectType { SPHERE, BOX, MESH };

// ── Gizmo modes ──────────────────────────────────────────────────────────────
enum class GizmoMode : int { NONE = 0, TRANSLATE = 1, ROTATE = 2, SCALE = 3 };

// ── Visualization fields ─────────────────────────────────────────────────────
enum class VisField : int { VELOCITY = 0, PRESSURE = 1, VORTICITY = 2 };

// ── UBO layout (std140, must match GLSL exactly) ─────────────────────────────
struct alignas(16) LBMParams_UBO {
    int   grid_size[4];   // Nx, Ny, Nz, step_count
    float params[4];      // tau, omega(=1/tau), 0, 0
    float inflow[4];      // ux, uy, uz, rho_in
    float domain[4];      // Lx, Ly, Lz, 0
};
static_assert(sizeof(LBMParams_UBO) == 64, "UBO alignment mismatch");
