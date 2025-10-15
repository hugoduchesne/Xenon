#pragma once

#include "Object3D.h"
#include "of3dPrimitives.h"

namespace scene {

/**
 * @brief Primitive 3D algorithmique : Cube
 *
 * Génère un cube procédural sans fichier externe
 */
class Cube3D : public Object3D {
public:
  Cube3D(float size = 100.0f, const std::string& name = "Cube");

  void update(float deltaTime) override;
  void draw() const override;

  scene::Bounds3D boundsLocal() const override;

  // Métadonnées de type (Lot F)
  std::string getTypeIcon() const override {
    return "Cube";
  }

  ofColor getTypeColor() const override {
    return ofColor::brown;
  }

  // Accesseurs
  float getSize() const {
    return size_;
  }

  void setSize(float size);

private:
  float size_;
  ofBoxPrimitive box_;

  void rebuildGeometry();
};

} // namespace scene
