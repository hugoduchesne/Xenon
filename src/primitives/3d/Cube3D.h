#pragma once

#include "Object3D.h"
#include "of3dPrimitives.h"

namespace scene {

/**
 * @brief Procedural 3D cube primitive
 *
 * Generates a procedural cube without external file
 */
class Cube3D : public Object3D {
public:
  Cube3D(float size = 100.0f, const std::string& name = "Cube");

  void update(float deltaTime) override;
  void draw() const override;

  scene::Bounds3D boundsLocal() const override;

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
