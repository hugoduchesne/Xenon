#pragma once

#include "Object2D.h"

#include <ofColor.h>

namespace scene {

/**
 * @brief Polygone régulier 2D
 */
class Polygon2D : public Object2D {
public:
  Polygon2D(int numSides = 6, float radius = 50.0f, const std::string& name = "Polygon");

  // Implémentation des méthodes virtuelles
  void update(float deltaTime) override;
  void draw() const override;
  scene::Bounds2D boundsLocal2D() const override;
  scene::Bounds2D boundsWorld2D() const;

  // Métadonnées de type (Lot F)
  std::string getTypeIcon() const override {
    return "Polygon";
  }

  ofColor getTypeColor() const override {
    return ofColor::cyan;
  }

  // Propriétés du polygone
  int getNumSides() const {
    return numSides_;
  }

  void setNumSides(int sides) {
    numSides_ = std::max(3, sides); // Au minimum un triangle
  }

  float getRadius() const {
    return radius_;
  }

  void setRadius(float radius) {
    radius_ = radius;
  }

  // Width/Height (pour compatibilité avec le panneau de propriétés)
  float getWidth() const {
    return radius_ * 2.0f;
  }

  void setWidth(float width) {
    radius_ = width / 2.0f;
  }

  float getHeight() const {
    return radius_ * 2.0f;
  }

  void setHeight(float height) {
    radius_ = height / 2.0f;
  }

  void setSize(float width, float height) {
    // Pour un polygone régulier, on utilise la moyenne
    radius_ = (width + height) / 4.0f;
  }

private:
  int numSides_;
  float radius_;

  // Helper pour draw() (Lot #2 refactor)
  void drawPolygon() const;
};

} // namespace scene
