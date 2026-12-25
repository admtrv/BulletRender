/*
 * CubeMapLoader.h
 */

#pragma once

#include "CubeMap.h"
#include "TextureLoader.h"

#include <array>
#include <memory>
#include <string>
#include <vector>

namespace BulletRender {
namespace render {

// decoded, before upload
struct CubeMapPixels {
    int faceSize = 0;
    std::array<std::vector<unsigned char>, CUBE_FACE_COUNT> faces;
    CubeMapConfig config;
    std::string path;

    bool empty() const { return faceSize == 0; }
};

class CubeMapLoader {
public:
    // six files or 4x3 cross:
    //       [+Y]
    //   [-X][+Z][+X][-Z]
    //       [-Y]
    static CubeMapPixels decodeFaces(const std::array<std::vector<unsigned char>, CUBE_FACE_COUNT>& bytes, const std::array<std::string, CUBE_FACE_COUNT>& names, const CubeMapConfig& cfg = {});
    static CubeMapPixels decodeCross(const std::vector<unsigned char>& bytes, const std::string& name, const CubeMapConfig& cfg = {});

    // uploading
    static std::shared_ptr<CubeMap> upload(const CubeMapPixels& pixels);
    static std::shared_ptr<CubeMap> uploadFaces(const std::array<const TexturePixels*, CUBE_FACE_COUNT>& faces, const CubeMapConfig& cfg = {});
};

} // namespace render
} // namespace BulletRender
