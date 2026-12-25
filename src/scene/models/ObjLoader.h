/*
 * ObjLoader.h
 */

#pragma once

#include "ModelLoader.h"

#include <string>
#include <vector>

namespace BulletRender {
namespace scene {

// wavefront obj, geometry only
class ObjLoader {
public:
    static std::vector<MeshData> decode(const std::string& text, const std::string& materials, const std::string& name);
};

} // namespace scene
} // namespace BulletRender
