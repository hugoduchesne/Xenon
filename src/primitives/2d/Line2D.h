#pragma once

#include "Object2D.h"

#include <ofColor.h>

namespace scene {

/**
 * @brief 2D line primitive
 */
class Line2D : public Object2D {
public:
  Line2D(float length = 100.0f, const std::string& name = "Line");

  // Implémentation des méthodes virtuelles
  void update(float deltaTime) override;
  void draw() const override;
  scene::Bounds2D boundsLocal2D() const override;
  scene::Bounds2D boundsWorld2D() const;

  // Métadonnées de type
  std::string getTypeIcon() const override {
    return "Line";
  }

  ofColor getTypeColor() const override {
    return ofColor::orange;
  }

  // Propriétés de la ligne
  float getLength() const {
    return length_;
  }

  void setLength(float length) {
    length_ = length;
  }

  // Width/Height (pour compatibilité avec le panneau de propriétés)
  float getWidth() const {
    return length_;
  }

  void setWidth(float width) {
    length_ = width;
  }

  float getHeight() const {
    return strokeWidth_; // La hauteur est l'épaisseur du trait
  }

  void setHeight(float height) {
    strokeWidth_ = height;
  }

  void setSize(float width, float height) {
    length_ = width;
    strokeWidth_ = height;
  }

private:
  float length_;
};

} // namespace scene
