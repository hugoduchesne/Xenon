#include "Sphere3D.h"

#include "of3dGraphics.h"
#include "ofGraphics.h"
#include "ofMaterial.h"
#include "render/Renderer.h"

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

  // Vérifier si l'éclairage est actif (via variable globale du Renderer)
  if (render::g_lightingActive) {
    // AVEC ÉCLAIRAGE : utiliser ofMaterial pour reflets/shininess
    ofMaterial mat;
    mat.setDiffuseColor(color_);
    mat.setSpecularColor(specularColor_);
    mat.setShininess(shininess_);
    mat.begin();

    if (wireframe_) {
      ofNoFill();
      sphere_.drawWireframe();
    } else {
      ofFill();
      sphere_.draw();
    }

    mat.end();
  } else {
    // SANS ÉCLAIRAGE : simple couleur (comme avant)
    ofSetColor(color_);

    if (wireframe_) {
      ofNoFill();
      sphere_.drawWireframe();
    } else {
      ofFill();
      sphere_.draw();
    }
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
