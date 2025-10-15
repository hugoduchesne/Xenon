#pragma once

#include "Object2D.h"

#include <ofColor.h>

namespace scene {

/**
 * @brief Ellipse 2D
 */
class Ellipse2D : public Object2D {
public:
  Ellipse2D(float radiusX = 50.0f, float radiusY = 50.0f, const std::string& name = "Ellipse");

  // Implémentation des méthodes virtuelles
  void update(float deltaTime) override;
  void draw() const override;
  scene::Bounds2D boundsLocal2D() const override;
  scene::Bounds2D boundsWorld2D() const; // Surcharge pour gérer correctement la rotation

  // Métadonnées de type (Lot F)
  std::string getTypeIcon() const override {
    return "Ellipse";
  }

  ofColor getTypeColor() const override {
    return ofColor::green;
  }

  // Rayons
  float getRadiusX() const {
    return radiusX_;
  }

  void setRadiusX(float radius) {
    radiusX_ = radius;
  }

  float getRadiusY() const {
    return radiusY_;
  }

  void setRadiusY(float radius) {
    radiusY_ = radius;
  }

  void setRadius(float radiusX, float radiusY) {
    radiusX_ = radiusX;
    radiusY_ = radiusY;
  }

  // Width/Height (pour compatibilité avec le panneau de propriétés)
  float getWidth() const {
    return radiusX_ * 2.0f;
  }

  void setWidth(float width) {
    radiusX_ = width / 2.0f;
  }

  float getHeight() const {
    return radiusY_ * 2.0f;
  }

  void setHeight(float height) {
    radiusY_ = height / 2.0f;
  }

  void setSize(float width, float height) {
    radiusX_ = width / 2.0f;
    radiusY_ = height / 2.0f;
  }

private:
  float radiusX_;
  float radiusY_;

  // Helper pour draw() (Lot #2 refactor)
  void drawEllipse() const;
};

} // namespace scene
