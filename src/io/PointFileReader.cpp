#include "PointFileReader.hpp"
#include <fstream>
#include <vector>

namespace spline {
std::vector<glm::vec2> loadPoints(const std::filesystem::path &filename) {
  std::ifstream file(filename);

  if (!file.is_open()) {
    throw std::runtime_error("Unable to open file : " + filename.string());
  }

  std::vector<glm::vec2> points;

  std::string line{};
  int lineNumber{};

  while (std::getline(file, line)) {
    lineNumber++;

    // Ignoring empty lines and whitespace-only lines
    if (line.find_first_not_of(" \t\r\n") == std::string::npos) {
      continue;
    }

    std::istringstream stream(line);

    float x{}, y{};
    char comma{};

    if (!(stream >> x >> comma >> y) || comma != ',' || !std::isfinite(x) ||
        !std::isfinite(y)) {
      throw std::runtime_error("Invalid point at line: " +
                               std::to_string(lineNumber));
    }

    stream >> std::ws;

    if (!stream.eof()) {
      throw std::runtime_error("Unexpected data at line: " +
                               std::to_string(lineNumber));
    }
    points.emplace_back(x, y);
  }

  if (points.size() < 2) {
    throw std::runtime_error("At least 2 points are required");
  }
  return points;
}
}; // namespace spline