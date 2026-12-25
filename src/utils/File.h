/*
 * File.h
 */

#pragma once

#include <optional>
#include <string>
#include <vector>

namespace BulletRender {
namespace utils {

std::optional<std::vector<unsigned char>> readFile(const std::string& path);
std::optional<std::string> readText(const std::string& path);

} // namespace utils
} // namespace BulletRender
