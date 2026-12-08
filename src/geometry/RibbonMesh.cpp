#include "RibbonMesh.hpp"
#include "GeometryTypes.hpp"
#include <cmath>
#include <cstdint>
#include <glm/geometric.hpp>
#include <stdexcept>

namespace spline {

namespace {
constexpr float kTangentEpsilon{0.000001f};
}

MeshData generateRibbonMesh(const sampledSpline &samples,
                            const RibbonSettings &settings) {
  if (samples.size() < 2) {
    throw std::runtime_error("At least two spline samples are required");
  }

  if (!std::isfinite(settings.width) || settings.width <= 0.0f) {
    throw std::invalid_argument("Width must be positive and finite");
  }

  if (!std::isfinite(settings.textureRepeatLength) ||
      settings.textureRepeatLength <= 0.0f) {
    throw std::invalid_argument(
        "Texture repeat length must be positive and finite");
  }

  MeshData mesh;

  mesh.vertices.reserve(samples.size() * 2);
  mesh.indices.reserve((samples.size() - 1) * 6);

  const float halfWidth = settings.width * 0.5f;

  for (std::size_t i{}; i < samples.size(); i++) {
    auto const &sample{samples[i]};

    const float length = glm::length(sample.derivative);

    if (!std::isfinite(length) || length < kTangentEpsilon) {
      throw std::runtime_error("Degenerate tangent at sample: " +
                               std::to_string(i));
    }
    const glm::vec2 tangent = sample.derivative / length;

    const glm::vec2 normal{-tangent.y, tangent.x};

    const glm::vec2 left = sample.position + normal * halfWidth;
    const glm::vec2 right = sample.position - normal * halfWidth;

    const float v = sample.arcLength / settings.textureRepeatLength;

    mesh.vertices.push_back({left, glm::vec2(0.0f, v)});
    mesh.vertices.push_back({right, glm::vec2(1.0f, v)});
  }

  for (std::size_t i{}; i + 1 < samples.size(); i++) {
    const auto base = static_cast<std::uint32_t>(2 * i);

    // clang-format off
    mesh.indices.insert(mesh.indices.end(), {
      base, base + 1, base + 2, 
      base + 1, base + 3, base + 2
    });
    //clang-format on

  }

  return mesh;
}

} // namespace spline