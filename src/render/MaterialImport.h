/*
 * MaterialImport.h
 */

#pragma once

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace BulletRender {
namespace render {

// .mtl entry, absolute paths
struct MaterialImport {
    std::string name;

    glm::vec3 diffuse{1.0f};
    glm::vec3 specular{0.5f};
    glm::vec3 emissive{0.0f};
    float shininess = 32.0f;

    std::string diffuseTexture;
    std::string specularTexture;
    std::string normalTexture;
    std::string emissiveTexture;
};

std::vector<MaterialImport> decodeMtl(const std::string& text, const std::string& directory);

} // namespace render
} // namespace BulletRender
