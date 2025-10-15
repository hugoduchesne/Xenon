#pragma once

#include "Object2D.h"

#include <ofColor.h>

namespace scene {

/**
 * @brief Étoile 2D
 */
class Star2D : public Object2D {
public:
  Star2D(int numBranches = 5,
         float outerRadius = 50.0f,
         float innerRadius = 25.0f,
         const std::string& name = "Star");

  // Implémentation des méthodes virtuelles
  void update(float deltaTime) override;
  void draw() const override;
  scene::Bounds2D boundsLocal2D() const override;
  scene::Bounds2D boundsWorld2D() const;

  // Métadonnées de type (Lot F)
  std::string getTypeIcon() const override {
    return "Star";
  }

  ofColor getTypeColor() const override {
    return ofColor::yellow;
  }

  // Propriétés de l'étoile
  int getNumBranches() const {
    return numBranches_;
  }

  void setNumBranches(int branches) {
    numBranches_ = std::max(3, branches);
  }

  float getOuterRadius() const {
    return outerRadius_;
  }

  void setOuterRadius(float radius) {
    outerRadius_ = radius;
  }

  float getInnerRadius() const {
    return innerRadius_;
  }

  void setInnerRadius(float radius) {
    innerRadius_ = radius;
  }

  // Width/Height (pour compatibilité avec le panneau de propriétés)
  float getWidth() const {
    return outerRadius_ * 2.0f;
  }

  void setWidth(float width) {
    float ratio = innerRadius_ / outerRadius_;
    outerRadius_ = width / 2.0f;
    innerRadius_ = outerRadius_ * ratio;
  }

  float getHeight() const {
    return outerRadius_ * 2.0f;
  }

  void setHeight(float height) {
    float ratio = innerRadius_ / outerRadius_;
    outerRadius_ = height / 2.0f;
    innerRadius_ = outerRadius_ * ratio;
  }

  void setSize(float width, float height) {
    float ratio = innerRadius_ / outerRadius_;
    outerRadius_ = (width + height) / 4.0f;
    innerRadius_ = outerRadius_ * ratio;
  }

private:
  int numBranches_;
  float outerRadius_;
  float innerRadius_;

  // Helper pour draw() (Lot #3 refactor)
  void drawStar() const;
};

} // namespace scene
