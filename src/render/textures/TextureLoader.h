/*
 * TextureLoader.h
 */

#pragma once

#include "Texture2D.h"

#include <memory>
#include <string>
#include <vector>

namespace BulletRender {
namespace render {

struct TextureLoadOptions {
    bool sRGB = false;     // off, pipeline in srgb
    bool generateMipmaps = true;
    bool flipVertically = false;
    SamplerConfig sampler{};
};

// decoded, before upload
struct TexturePixels {
    int width = 0;
    int height = 0;
    std::vector<unsigned char> data;
    TextureLoadOptions options;
    std::string path;

    bool empty() const { return data.empty(); }
};

class TextureLoader {
public:
    static TexturePixels decode(const std::vector<unsigned char>& bytes, const std::string& name, const TextureLoadOptions& options = {});
    static std::shared_ptr<Texture2D> upload(const TexturePixels& pixels);
};

} // namespace render
} // namespace BulletRender
