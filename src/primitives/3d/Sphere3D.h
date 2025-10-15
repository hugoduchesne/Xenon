#pragma once

#include "Object3D.h"
#include "of3dPrimitives.h"

namespace scene {

/**
 * @brief Primitive 3D algorithmique : Sphère
 *
 * Génère une sphère procédurale sans fichier externe
 */
class Sphere3D : public Object3D {
public:
  Sphere3D(float radius = 50.0f, int resolution = 32, const std::string& name = "Sphere");

  void update(float deltaTime) override;
  void draw() const override;

  scene::Bounds3D boundsLocal() const override;

  // Métadonnées de type (Lot F)
  std::string getTypeIcon() const override {
    return "Sphere";
  }

  ofColor getTypeColor() const override {
    return ofColor::purple;
  }

  // Accesseurs
  float getRadius() const {
    return radius_;
  }

  void setRadius(float radius);

  int getResolution() const {
    return resolution_;
  }

  void setResolution(int resolution);

private:
  float radius_;
  int resolution_;
  ofSpherePrimitive sphere_;

  void rebuildGeometry();
};

} // namespace scene
