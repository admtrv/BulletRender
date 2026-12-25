/*
 * Shaders.h
 */

#pragma once

#include <string_view>

namespace BulletRender {
namespace render {

std::string_view builtinShader(std::string_view name);     // by file name, empty if unknown

} // namespace render
} // namespace BulletRender
