#include "Settings.hpp"
#include <cmath>
#include <stdexcept>

namespace spline {
namespace {
float parseWidth(const std::string &input) {
  std::size_t parsed{};
  float width{};

  try {
    width = std::stof(input, &parsed);
  } catch (const std::invalid_argument &) {
    throw std::invalid_argument("Invalid geometry width: " + input);
  } catch (const std::out_of_range &) {
    throw std::invalid_argument("Geometry width is out of range: " + input);
  }

  if (parsed != input.size() || !std::isfinite(width) || width <= 0.0f) {
    throw std::invalid_argument("width must be positive finite number");
  }

  return width;
}
} // namespace

ApplicationSettings parseArguements(int argc, char *argv[]) {
  if (argc != 4) {
    throw std::invalid_argument(
        "Usage: Spline <points-file> <texture-file> <width> ");
  }

  ApplicationSettings settings;

  settings.pointsFile = argv[1];
  settings.textureFile = argv[2];

  settings.geometry.ribbon.width = parseWidth(argv[3]);

  return settings;
}

} // namespace spline