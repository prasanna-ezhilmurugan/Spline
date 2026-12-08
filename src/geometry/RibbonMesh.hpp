#pragma once

#include "GeometryTypes.hpp"

namespace spline {

struct RibbonSettings {
  float width{0.6f};
  float textureRepeatLength{1.0f};
};

[[nodiscard]]
MeshData generateRibbonMesh(const sampledSpline &sample,
                            const RibbonSettings &settings);
} // namespace spline