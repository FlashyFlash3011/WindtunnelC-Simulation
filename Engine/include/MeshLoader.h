#pragma once
#include "SceneObject.h"
#include <string>

namespace MeshLoader {
    // Load .obj or .stl file.  Fills obj->triangles, obj->renderMesh, obj->aabbMin/Max.
    // Centers and normalises the mesh to fit inside a unit cube.
    // Returns true on success.
    bool Load(const std::string& path, SceneObject* obj);
}
