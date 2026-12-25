/*
 * FontLoader.cpp
 */

#include "FontLoader.h"

#include <iostream>

namespace BulletRender {
namespace render {

std::shared_ptr<Font> FontLoader::upload(std::vector<unsigned char> data)
{
    if (data.empty())
    {
        return nullptr;
    }

    auto font = std::make_shared<Font>(std::move(data));

    if (!font->isLoaded())
    {
        std::cerr << "font load failed, not a ttf\n";
        return nullptr;
    }

    return font;
}

} // namespace render
} // namespace BulletRender
