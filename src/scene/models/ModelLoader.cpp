/*
 * ModelLoader.cpp
 */

#include "ModelLoader.h"

#include "utils/Debug.h"

#include "ObjLoader.h"

#include <filesystem>
#include <iostream>

namespace BulletRender {
namespace scene {

// reader by extension
std::vector<MeshData> ModelLoader::decode(const std::string& text, const std::string& materials, const std::string& name)
{
    const std::string extension = std::filesystem::path(name).extension().string();

    if (extension == ".obj" || extension == ".OBJ")
    {
        return ObjLoader::decode(text, materials, name);
    }

    std::cerr << "no loader for model: " << name << '\n';
    return {};
}

std::shared_ptr<Model> ModelLoader::upload(const std::vector<MeshData>& meshes, const std::string& path)
{
    if (meshes.empty())
    {
        return nullptr;
    }

    auto model = std::make_shared<Model>();
    model->setName(path);

    for (const MeshData& mesh : meshes)
    {
        model->addMesh(mesh.vertices, mesh.indices);
    }

    for (const Mesh& mesh : model->getMeshes())
    {
        utils::setLabel(GL_VERTEX_ARRAY, mesh.getVao(), path);
    }

    return model;
}

} // namespace scene
} // namespace BulletRender
