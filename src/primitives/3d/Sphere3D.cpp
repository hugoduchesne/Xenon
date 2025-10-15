#include "Sphere3D.h"

#include "of3dGraphics.h"
#include "ofGraphics.h"

namespace scene {

Sphere3D::Sphere3D(float radius, int resolution, const std::string& name)
    : Object3D(name), radius_(radius), resolution_(resolution) {
  rebuildGeometry();
}

void Sphere3D::update(float deltaTime) {
  Object3D::update(deltaTime);
}

void Sphere3D::draw() const {
  if (!visible_)
    return;

  ofPushMatrix();
  ofPushStyle();

  // Appliquer la transformation depuis SceneNode
  glm::vec3 pos = getLocalPosition();
  glm::vec3 rot = getLocalRotation(); // En radians
  glm::vec3 scale = getLocalScale();

  ofTranslate(pos);
  ofRotateXDeg(glm::degrees(rot.x));
  ofRotateYDeg(glm::degrees(rot.y));
  ofRotateZDeg(glm::degrees(rot.z));
  ofScale(scale);

  // Appliquer la couleur
  ofSetColor(color_);

  // Dessiner la sphère
  if (wireframe_) {
    ofNoFill();
    ofDrawSphere(0, 0, 0, radius_);
  } else {
    ofFill();
    ofDrawSphere(0, 0, 0, radius_);
  }

  ofPopStyle();
  ofPopMatrix();
}

scene::Bounds3D Sphere3D::boundsLocal() const {
  float r = radius_;
  return scene::Bounds3D::fromCenterSize(glm::vec3(0.0f), glm::vec3(r * 2, r * 2, r * 2));
}

void Sphere3D::setRadius(float radius) {
  radius_ = radius;
  rebuildGeometry();
}

void Sphere3D::setResolution(int resolution) {
  resolution_ = resolution;
  rebuildGeometry();
}

void Sphere3D::rebuildGeometry() {
  sphere_.setRadius(radius_);
  sphere_.setResolution(resolution_);
}

} // namespace scene
