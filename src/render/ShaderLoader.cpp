/*
 * ShaderLoader.cpp
 */

#include "ShaderLoader.h"

#include "render/Shaders.h"

#include <iostream>

namespace BulletRender {
namespace render {

std::shared_ptr<GraphicsShader> ShaderLoader::load(const std::string& name)
{
    const std::string vertex(builtinShader(name + ".vert.glsl"));
    const std::string fragment(builtinShader(name + ".frag.glsl"));

    if (vertex.empty() || fragment.empty())
    {
        std::cerr << "shader source missing: " << name << '\n';
        return nullptr;
    }

    auto shader = std::make_shared<GraphicsShader>(vertex, fragment, name);

    return shader->isValid() ? shader : nullptr;
}

} // namespace render
} // namespace BulletRender
