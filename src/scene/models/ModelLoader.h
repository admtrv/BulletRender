/*
 * ModelLoader.h
 */

#pragma once

#include "Model.h"

#include <memory>
#include <string>
#include <vector>

namespace BulletRender {
namespace scene {

// decoded, before upload
struct MeshData {
    std::vector<Vertex> vertices;
    std::vector<unsigned> indices;
};

class ModelLoader {
public:
    static std::vector<MeshData> decode(const std::string& text, const std::string& materials, const std::string& name);
    static std::shared_ptr<Model> upload(const std::vector<MeshData>& meshes, const std::string& path = {});
};

} // namespace scene
} // namespace BulletRender
