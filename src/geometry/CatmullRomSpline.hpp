#pragma once

#include "GeometryTypes.hpp"
#include <cstddef>
#include <glm/glm.hpp>
#include <vector>

namespace spline {

class CatmullRomSpline {
public:
  explicit CatmullRomSpline(std::vector<glm::vec2> controlPoints);

  [[nodiscard]] sampledSpline sample(int subdivisions) const;

  [[nodiscard]] std::size_t segmentCount() const noexcept;

  [[nodiscard]] const std::vector<glm::vec2> &controlPoints() const noexcept;

private:
  std::vector<glm::vec2> controlPoints_;
};

} // namespace spline