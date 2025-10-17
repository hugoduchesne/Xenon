#include "Cube3D.h"

#include "of3dGraphics.h"
#include "ofGraphics.h"
#include "ofMaterial.h"
#include "render/Renderer.h"

namespace scene {

Cube3D::Cube3D(float size, const std::string& name) : Object3D(name), size_(size) {
  rebuildGeometry();
}

void Cube3D::update(float deltaTime) {
  Object3D::update(deltaTime);
}

void Cube3D::draw() const {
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
      box_.drawWireframe();
    } else {
      ofFill();
      box_.draw();
    }

    mat.end();
  } else {
    // SANS ÉCLAIRAGE : simple couleur (comme avant)
    ofSetColor(color_);

    if (wireframe_) {
      ofNoFill();
      box_.drawWireframe();
    } else {
      ofFill();
      box_.draw();
    }
  }

  ofPopStyle();
  ofPopMatrix();
}

scene::Bounds3D Cube3D::boundsLocal() const {
  return scene::Bounds3D::fromCenterSize(glm::vec3(0.0f), glm::vec3(size_, size_, size_));
}

void Cube3D::setSize(float size) {
  size_ = size;
  rebuildGeometry();
}

void Cube3D::rebuildGeometry() {
  box_.set(size_);
}

} // namespace scene
