/*
 * Fonts.h
 */

#pragma once

#include "imgui.h"

#include <string_view>

namespace BulletRender {
namespace interface {

std::string_view builtinFont(std::string_view name);     // by file name, empty if unknown

class Fonts {
public:
    static void setScale(float scale);
    static void apply();     // between frames, needs imgui context

    static float getScale() { return s_scale; }

private:
    static float s_scale;
    static bool s_loaded;
};

} // namespace interface
} // namespace BulletRender
