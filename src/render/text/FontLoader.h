/*
 * FontLoader.h
 */

#pragma once

#include "Font.h"

#include <memory>
#include <string>
#include <vector>

namespace BulletRender {
namespace render {

class FontLoader {
public:
    static std::shared_ptr<Font> upload(std::vector<unsigned char> data);
};

} // namespace render
} // namespace BulletRender
