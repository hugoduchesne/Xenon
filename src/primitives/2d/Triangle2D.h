#pragma once

#include "Object2D.h"

#include <ofColor.h>

namespace scene {

/**
 * @brief 2D equilateral triangle primitive
 */
class Triangle2D : public Object2D {
public:
  Triangle2D(float size = 100.0f, const std::string& name = "Triangle");

  // Implementation of virtual methods
  void update(float deltaTime) override;
  void draw() const override;
  scene::Bounds2D boundsLocal2D() const override;
  scene::Bounds2D boundsWorld2D() const;

  // Type metadata (Lot F)
  std::string getTypeIcon() const override {
    return "Triangle";
  }

  ofColor getTypeColor() const override {
    return ofColor::magenta;
  }

  // Triangle properties
  float getSize() const {
    return size_;
  }

  void setSize(float size) {
    size_ = size;
  }

  // Width/Height (for properties panel compatibility)
  float getWidth() const {
    return size_;
  }

  void setWidth(float width) {
    size_ = width;
  }

  float getHeight() const {
    return size_ * 0.866f; // height of an equilateral triangle
  }

  void setHeight(float height) {
    size_ = height / 0.866f;
  }

  void setSize(float width, float height) {
    size_ = width;
  }

private:
  float size_;

  void drawTriangle() const;
};

} // namespace scene
