# Windtunnel — Real-Time 3D CFD Wind Tunnel Simulator

A real-time computational fluid dynamics simulator using the **D3Q19 Lattice Boltzmann Method** (LBM) accelerated entirely via **OpenGL 4.5 Compute Shaders** (no CUDA required — runs on any AMD, Intel, or NVIDIA GPU with OpenGL 4.3+).

---

## Architecture

```
┌──────────────────────────────────┐
│  C# WPF (.NET 8) UI              │  MVVM, HwndHost viewport, dark theme
│  UI/WindtunnelUI.csproj          │
└──────────────┬───────────────────┘
               │ P/Invoke via managed ref class
┌──────────────▼───────────────────┐
│  C++/CLI Bridge (.NET 4.8)       │  WindtunnelBridge.dll (/clr)
│  Bridge/src/EngineWrapper.cpp    │
└──────────────┬───────────────────┘
               │ extern "C" C API
┌──────────────▼───────────────────┐
│  C++20 Engine (native DLL)       │  WindtunnelEngine.dll
│  Engine/src/                     │
│  ├── Engine.cpp      orchestration│
│  ├── LBMSolver.cpp   physics      │
│  ├── Renderer.cpp    OpenGL 4.5   │
│  ├── Voxelizer.cpp   bg thread    │
│  ├── Camera.cpp      orbit cam    │
│  ├── SceneObject.cpp meshes       │
│  └── MeshLoader.cpp  OBJ/STL     │
└──────────────┬───────────────────┘
               │ OpenGL compute shaders
┌──────────────▼───────────────────┐
│  GLSL Compute / Vertex / Frag    │
│  Shaders/                        │
│  ├── lbm_streaming.comp          │
│  ├── lbm_collision.comp          │
│  ├── lbm_vorticity.comp          │
│  ├── particle_advect.comp        │
│  ├── particle.vert / .frag       │
│  ├── slice.vert / .frag          │
│  ├── object.vert / .frag         │
│  └── gizmo.vert / .frag          │
└──────────────────────────────────┘
```

## Physics

| Feature | Implementation |
|---|---|
| LBM model | D3Q19 BGK |
| Inflow BC | Zou-He velocity (x = 0 face) |
| Outflow BC | Zero-gradient (x = Nx-1 face) |
| Solids | Bounce-back no-slip |
| Grid | 256 × 64 × 64 voxels (≈ 1 M cells) |
| Compute dispatch | 8 × 8 × 4 workgroups (LBM), 256 × 1 × 1 (particles) |
| Particle advection | RK2 Heun, trilinear velocity interpolation |
| Slice rendering | Trilinear sampling, turbo colormap (6-stop GLSL) |

## Prerequisites

| Tool | Version |
|---|---|
| Visual Studio | 2022 (with C++ and .NET Desktop workloads) |
| CMake | ≥ 3.20 |
| vcpkg | Latest |
| .NET SDK | 8.0 |
| GPU driver | OpenGL 4.5 core profile |

## Build

```powershell
# 1. Install vcpkg dependencies
vcpkg install glew glm tinyobjloader --triplet x64-windows

# 2. Configure (set DCMAKE_TOOLCHAIN_FILE to your vcpkg root)
cmake -B build -S . -G "Visual Studio 17 2022" -A x64 `
      -DCMAKE_TOOLCHAIN_FILE="C:/vcpkg/scripts/buildsystems/vcpkg.cmake"

# 3. Build engine + bridge
cmake --build build --config Release

# 4. Build UI (point BridgeBinDir at the cmake output bin/)
cd UI
dotnet build -c Release -p:BridgeBinDir=..\build\bin\Release
```

## Running

```powershell
# From the UI output directory (or via dotnet run)
cd UI\bin\Release\net8.0-windows
.\WindtunnelUI.exe
```

The native DLLs (`WindtunnelEngine.dll`, `WindtunnelBridge.dll`, `glew32.dll`) and the `Shaders/` folder must be alongside the executable — the CMake `CopyShaders` target and the `.csproj` `CopyToOutputDirectory` directives handle this automatically.

## Controls

| Action | Input |
|---|---|
| Orbit camera | Left-drag in viewport |
| Pan camera | Middle-drag |
| Zoom | Scroll wheel |
| Select object | Left-click on object |
| Move / rotate / scale | Drag gizmo axis (toolbar: Move / Rotate / Scale) |
| Play / Pause simulation | ▶ / ⏸ button |
| Reset simulation | ⏹ Reset button |

## Configuration

All simulation parameters are exposed in the right panel at runtime:

- **Wind Speed** — inflow velocity (m/s), maps to lattice Mach < 0.15
- **Kinematic Viscosity** — fluid viscosity (m²/s), controls Reynolds number
- **Active Field** — velocity magnitude / pressure / vorticity colormap
- **Particle Count** — number of advected streamline particles (up to 50 000)
- **Slice Plane** — axis (X/Y/Z) and normalised position [0, 1]
