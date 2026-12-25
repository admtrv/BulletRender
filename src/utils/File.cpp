/*
 * File.cpp
 */

#include "File.h"

#include <filesystem>
#include <fstream>

namespace BulletRender {
namespace utils {

std::optional<std::vector<unsigned char>> readFile(const std::string& path)
{
    std::error_code error;
    const uintmax_t size = std::filesystem::file_size(path, error);

    if (error)
    {
        return std::nullopt;
    }

    std::ifstream file(path, std::ios::binary);
    std::vector<unsigned char> bytes(size);

    if (!file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(size)))
    {
        return std::nullopt;
    }

    return bytes;
}

std::optional<std::string> readText(const std::string& path)
{
    const std::optional<std::vector<unsigned char>> bytes = readFile(path);

    return bytes ? std::optional<std::string>(std::in_place, bytes->begin(), bytes->end()) : std::nullopt;
}

} // namespace utils
} // namespace BulletRender
