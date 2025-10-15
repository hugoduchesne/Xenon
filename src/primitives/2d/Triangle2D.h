#pragma once

#include "Object2D.h"

#include <ofColor.h>

namespace scene {

/**
 * @brief Triangle équilatéral 2D
 */
class Triangle2D : public Object2D {
public:
  Triangle2D(float size = 100.0f, const std::string& name = "Triangle");

  // Implémentation des méthodes virtuelles
  void update(float deltaTime) override;
  void draw() const override;
  scene::Bounds2D boundsLocal2D() const override;
  scene::Bounds2D boundsWorld2D() const;

  // Métadonnées de type (Lot F)
  std::string getTypeIcon() const override {
    return "Triangle";
  }

  ofColor getTypeColor() const override {
    return ofColor::magenta;
  }

  // Propriétés du triangle
  float getSize() const {
    return size_;
  }

  void setSize(float size) {
    size_ = size;
  }

  // Width/Height (pour compatibilité avec le panneau de propriétés)
  float getWidth() const {
    return size_;
  }

  void setWidth(float width) {
    size_ = width;
  }

  float getHeight() const {
    return size_ * 0.866f; // hauteur d'un triangle équilatéral
  }

  void setHeight(float height) {
    size_ = height / 0.866f;
  }

  void setSize(float width, float height) {
    size_ = width;
  }

private:
  float size_;

  // Helper pour draw() (Lot #3 refactor)
  void drawTriangle() const;
};

} // namespace scene
