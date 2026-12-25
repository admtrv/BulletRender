/*
 * Fonts.cpp
 */

#include "interface/elements/Fonts.h"

#include "Config.h"

namespace BulletRender {
namespace interface {

float Fonts::s_scale = config::FontScale;
bool Fonts::s_loaded = false;

static const ImWchar GLYPH_RANGES[] = {
    0x0020, 0x00FF,     // latin
    0x2500, 0x257F,     // box drawing
    0
};

void Fonts::setScale(float scale)
{
    s_scale = scale;

    if (ImGui::GetCurrentContext() != nullptr)
    {
        ImGui::GetStyle().FontScaleMain = scale;
    }
}

void Fonts::apply()
{
    if (s_loaded)
    {
        return;
    }

    const std::string_view data = builtinFont(config::FontName);

    ImFontConfig fontConfig;
    fontConfig.FontDataOwnedByAtlas = false;

    // imgui never writes into font data
    ImGui::GetIO().Fonts->AddFontFromMemoryTTF(const_cast<char*>(data.data()), static_cast<int>(data.size()), config::FontSize, &fontConfig, GLYPH_RANGES);

    ImGui::GetStyle().FontScaleMain = s_scale;
    s_loaded = true;
}

} // namespace interface
} // namespace BulletRender
