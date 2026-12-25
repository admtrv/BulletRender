/*
 * ShaderLoader.h
 */

#pragma once

#include "Shader.h"

#include <memory>
#include <string>

namespace BulletRender {
namespace render {

class ShaderLoader {
public:
    static std::shared_ptr<GraphicsShader> load(const std::string& name);       // "grid" -> grid.vert.glsl + grid.frag.glsl
};

} // namespace render
} // namespace BulletRender
