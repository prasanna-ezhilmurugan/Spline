#pragma once

#include <filesystem>
#include <glm/ext/vector_float2.hpp>
#include <vector>

#include <glm/glm.hpp>

namespace spline {

[[nodiscard]]
std::vector<glm::vec2> loadPoints(const std::filesystem::path &filename);

}