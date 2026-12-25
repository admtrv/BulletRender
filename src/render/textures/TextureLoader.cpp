/*
 * TextureLoader.cpp
 */

#include "TextureLoader.h"

#include "utils/Debug.h"

#include <stb_image.h>

#include <iostream>

namespace BulletRender {
namespace render {

constexpr int CHANNELS = 4;

TexturePixels TextureLoader::decode(const std::vector<unsigned char>& bytes, const std::string& name, const TextureLoadOptions& options)
{
    TexturePixels pixels;
    pixels.options = options;
    pixels.path = name;

    // thread local, parallel decode
    stbi_set_flip_vertically_on_load_thread(options.flipVertically ? 1 : 0);

    int channels = 0;
    stbi_uc* read = stbi_load_from_memory(bytes.data(), int(bytes.size()), &pixels.width, &pixels.height, &channels, CHANNELS);

    if (!read)
    {
        std::cerr << "texture decode failed: " << name << " (" << stbi_failure_reason() << ")\n";
        return pixels;
    }

    pixels.data.assign(read, read + size_t(pixels.width) * pixels.height * CHANNELS);
    stbi_image_free(read);

    return pixels;
}

std::shared_ptr<Texture2D> TextureLoader::upload(const TexturePixels& pixels)
{
    if (pixels.empty())
    {
        return nullptr;
    }

    Texture2DConfig config;
    config.internalFormat = GL_RGBA8;
    config.sRGB = pixels.options.sRGB;
    config.generateMipmaps = pixels.options.generateMipmaps;
    config.sampler = pixels.options.sampler;

    auto texture = std::make_shared<Texture2D>(pixels.width, pixels.height, config);
    texture->uploadPixels(pixels.data.data(), GL_RGBA, GL_UNSIGNED_BYTE);

    utils::setLabel(GL_TEXTURE, texture->id(), pixels.path);

    return texture;
}

} // namespace render
} // namespace BulletRender
