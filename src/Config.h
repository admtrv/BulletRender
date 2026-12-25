/*
 * Config.h
 */

#pragma once

namespace BulletRender {
namespace config {

// opengl version, macos has no newer
constexpr int OpenGLMajor = 4;
#ifdef __APPLE__
constexpr int OpenGLMinor = 1;
#else
constexpr int OpenGLMinor = 6;
#endif

// glsl version
constexpr const char* GLSLVersion = "#version 330";

// ui font
constexpr const char* FontName = "DejaVuSansMono.ttf";
constexpr float FontSize = 15.0f;
constexpr float FontScale = 1.3f;       // starting ui scale

} // namespace config
} // namespace BulletRender