#pragma once

#include "Object2D.h"

#include <ofColor.h>

namespace scene {

/**
 * @brief Rectangle 2D avec propriétés de style
 */
class Rectangle2D : public Object2D {
public:
  Rectangle2D(float width = 100.0f, float height = 100.0f, const std::string& name = "Rectangle");

  // Implémentation des méthodes virtuelles
  void update(float deltaTime) override;
  void draw() const override;
  scene::Bounds2D boundsLocal2D() const override;

  // Métadonnées de type (Lot F)
  std::string getTypeIcon() const override {
    return "Rectangle";
  }

  ofColor getTypeColor() const override {
    return ofColor::blue;
  }

  // Dimensions
  float getWidth() const {
    return width_;
  }

  void setWidth(float width) {
    width_ = width;
  }

  float getHeight() const {
    return height_;
  }

  void setHeight(float height) {
    height_ = height;
  }

  void setSize(float width, float height) {
    width_ = width;
    height_ = height;
  }

private:
  float width_;
  float height_;

  // Helper pour draw() (Lot #2 refactor)
  void drawRectangle() const;
};

} // namespace scene
