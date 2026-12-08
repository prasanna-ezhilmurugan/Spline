#pragma once

#include "../geometry/RibbonMesh.hpp"

#include <filesystem>
#include <string>

namespace spline {

struct GeometrySettings {
  int subdivisions{32};
  RibbonSettings ribbon{};
};

struct WindowSettings {
  int width{1280};
  int height{800};
  std::string title{"Spline"};
};

struct ApplicationSettings {
  std::filesystem::path pointsFile;
  std::filesystem::path textureFile;

  GeometrySettings geometry{};
  WindowSettings window{};
};

[[nodiscard]]
ApplicationSettings parseArguements(int argc, char *argv[]);

} // namespace spline