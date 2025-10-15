#include "PrimitiveFactory.h"

#include <stdexcept>

namespace primitives {

// ========== HELPERS DE VALIDATION ==========

void PrimitiveFactory::validatePositive(float value, const std::string& paramName) {
  if (value <= 0.0f) {
    throw std::invalid_argument(paramName + " must be positive (got " + std::to_string(value) + ")");
  }
}

void PrimitiveFactory::validatePositiveInt(int value, const std::string& paramName) {
  if (value <= 0) {
    throw std::invalid_argument(paramName + " must be positive (got " + std::to_string(value) + ")");
  }
}

void PrimitiveFactory::validateRange(float value, float min, float max, const std::string& paramName) {
  if (value < min || value > max) {
    throw std::invalid_argument(paramName + " must be in range [" + std::to_string(min) + ", "
                                + std::to_string(max) + "] (got " + std::to_string(value) + ")");
  }
}

// ========== PRIMITIVES 2D ==========

std::unique_ptr<scene::Rectangle2D>
PrimitiveFactory::createRectangle(float width, float height, const std::string& name) {
  validatePositive(width, "width");
  validatePositive(height, "height");

  return std::make_unique<scene::Rectangle2D>(width, height, name);
}

std::unique_ptr<scene::Ellipse2D>
PrimitiveFactory::createEllipse(float radiusX, float radiusY, const std::string& name) {
  validatePositive(radiusX, "radiusX");
  validatePositive(radiusY, "radiusY");

  return std::make_unique<scene::Ellipse2D>(radiusX, radiusY, name);
}

std::unique_ptr<scene::Polygon2D>
PrimitiveFactory::createPolygon(int numSides, float radius, const std::string& name) {
  if (numSides < 3) {
    throw std::invalid_argument("numSides must be >= 3 for a polygon (got " + std::to_string(numSides) + ")");
  }
  validatePositive(radius, "radius");

  return std::make_unique<scene::Polygon2D>(numSides, radius, name);
}

std::unique_ptr<scene::Star2D>
PrimitiveFactory::createStar(int numBranches, float outerRadius, float innerRadius, const std::string& name) {
  if (numBranches < 3) {
    throw std::invalid_argument("numBranches must be >= 3 for a star (got " + std::to_string(numBranches)
                                + ")");
  }
  validatePositive(outerRadius, "outerRadius");
  validatePositive(innerRadius, "innerRadius");

  if (innerRadius >= outerRadius) {
    throw std::invalid_argument("innerRadius (" + std::to_string(innerRadius) + ") must be < outerRadius ("
                                + std::to_string(outerRadius) + ")");
  }

  return std::make_unique<scene::Star2D>(numBranches, outerRadius, innerRadius, name);
}

std::unique_ptr<scene::Triangle2D> PrimitiveFactory::createTriangle(float size, const std::string& name) {
  validatePositive(size, "size");

  return std::make_unique<scene::Triangle2D>(size, name);
}

std::unique_ptr<scene::Line2D> PrimitiveFactory::createLine(float length, const std::string& name) {
  validatePositive(length, "length");

  return std::make_unique<scene::Line2D>(length, name);
}

// ========== PRIMITIVES 3D ==========

std::unique_ptr<scene::Sphere3D>
PrimitiveFactory::createSphere(float radius, int resolution, const std::string& name) {
  validatePositive(radius, "radius");

  if (resolution < 4) {
    throw std::invalid_argument("resolution must be >= 4 for a sphere (got " + std::to_string(resolution)
                                + ")");
  }

  return std::make_unique<scene::Sphere3D>(radius, resolution, name);
}

std::unique_ptr<scene::Cube3D> PrimitiveFactory::createCube(float size, const std::string& name) {
  validatePositive(size, "size");

  return std::make_unique<scene::Cube3D>(size, name);
}

} // namespace primitives
