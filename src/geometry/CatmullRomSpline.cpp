#include "CatmullRomSpline.hpp"
#include "GeometryTypes.hpp"
#include <cmath>
#include <cstddef>
#include <glm/ext/vector_float2.hpp>
#include <glm/geometric.hpp>
#include <glm/glm.hpp>
#include <stdexcept>
#include <vector>

namespace spline {

namespace {

glm::vec2 catmullRom(const glm::vec2 &p0, const glm::vec2 &p1,
                     const glm::vec2 &p2, const glm::vec2 &p3, float t) {

  float t2 = t * t;
  float t3 = t * t2;

  return 0.5f * ((2.0f * p1) + (-p0 + p2) * t +
                 (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2 +
                 (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3);
}

glm::vec2 catmullRomDerivative(const glm::vec2 &p0, const glm::vec2 &p1,
                               const glm::vec2 &p2, const glm::vec2 &p3,
                               float t) {
  float t2 = t * t;

  return 0.5f *
         ((-p0 + p2) + (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * 2.0f * t +
          (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * 3.0f * t2);
}

} // namespace

CatmullRomSpline::CatmullRomSpline(std::vector<glm::vec2> controlPoints)
    : controlPoints_(std::move(controlPoints)) {
  if (controlPoints_.size() < 2) {
    throw std::runtime_error("Atleast two control points are required");
  }

  for (const auto &point : controlPoints_) {
    if (!std::isfinite(point.x) || !std::isfinite(point.y)) {
      throw std::runtime_error("Contorl points must be finite");
    }
  }
}

std::size_t CatmullRomSpline::segmentCount() const noexcept {
  return controlPoints_.size() - 1;
}

const std::vector<glm::vec2> &CatmullRomSpline::controlPoints() const noexcept {
  return controlPoints_;
}

sampledSpline CatmullRomSpline::sample(int subdivisions) const {
  if (subdivisions < 1) {
    throw std::runtime_error("Spline subdivision must be positive");
  }

  sampledSpline sample;

  sample.reserve(segmentCount() * static_cast<size_t>(subdivisions) + 1);

  auto appendSample = [&sample](const glm::vec2 &position,
                                const glm::vec2 &derivative) {
    float arcLength{0.0f};

    if (!sample.empty()) {
      const auto &previous = sample.back();

      arcLength +=
          previous.arcLength + glm::distance(previous.position, position);
    }

    sample.push_back({position, derivative, arcLength});
  };

  for (std::size_t i{}; i < segmentCount(); i++) {
    const auto &p1 = controlPoints_.at(i);
    const auto &p2 = controlPoints_.at(i + 1);

    // Extrapolate phantom points at the endpoints
    const glm::vec2 p0 = (i == 0) ? 2.0f * p1 - p2 : controlPoints_.at(i - 1);
    const glm::vec2 p3 = (i + 2 < controlPoints_.size())
                             ? controlPoints_.at(i + 2)
                             : 2.0f * p2 - p1;

    // Exclude each segment's final endpoint to
    // avoid duplicating shared control points
    for (int j{}; j < subdivisions; j++) {
      const float t = static_cast<float>(j) / static_cast<float>(subdivisions);

      appendSample(catmullRom(p0, p1, p2, p3, t),
                   catmullRomDerivative(p0, p1, p2, p3, t));
    }

    if (i + 1 == segmentCount()) {
      appendSample(p2, catmullRomDerivative(p0, p1, p2, p3, 1.0f));
    }
  }

  return sample;
}

} // namespace spline