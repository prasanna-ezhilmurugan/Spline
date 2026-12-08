#pragma once

#include <cstdint>
#include <glm/ext/vector_float2.hpp>
#include <glm/glm.hpp>
#include <vector>

namespace spline {
struct SplineSample {
  glm::vec2 position{0.0f};
  glm::vec2 derivative{0.0f};
  float arcLength{0.0f};
};

using sampledSpline = std::vector<SplineSample>;

struct Vertex {
  glm::vec2 postion{0.0f};
  glm::vec2 uv{0.0f};
};

struct MeshData {
  std::vector<Vertex> vertices;
  std::vector<std::uint32_t> indices;
};
} // namespace spline