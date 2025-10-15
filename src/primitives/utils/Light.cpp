#include "Light.h"

#include "ofGraphics.h"
#include "ofMain.h"

#include <algorithm>

namespace scene {

Light::Light(LightType type, const std::string& name) : Object3D(name), type_(type) {
  // Couleur par défaut pour les lumières
  setColor(ofColor::yellow);
}

void Light::update(float deltaTime) {
  Object3D::update(deltaTime);

  // Mise à jour spécifique aux lumières si nécessaire
  // Par exemple, animation de l'intensité, etc.
}

void Light::draw() const {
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

  // Couleur de la lumière
  ofSetColor(lightColor_);

  // Dessiner une représentation visuelle de la lumière
  switch (type_) {
  case LightType::POINT: {
    // Sphère pour une lumière ponctuelle
    ofDrawSphere(0, 0, 0, 10.0f * intensity_);
    break;
  }
  case LightType::DIRECTIONAL: {
    // Flèche pour une lumière directionnelle
    ofSetLineWidth(3.0f);
    ofDrawArrow(glm::vec3(0), direction_ * 50.0f, 5.0f);
    break;
  }
  case LightType::SPOT: {
    // Cône pour un spot
    ofSetLineWidth(2.0f);
    float coneHeight = 30.0f;
    float coneRadius = coneHeight * tan(glm::radians(coneAngle_ / 2.0f));

    // Dessiner le cône
    ofDrawCone(0, 0, 0, coneRadius, coneHeight);
    break;
  }
  }

  // Dessiner l'icône de lumière
  ofSetColor(lightColor_);
  ofDrawSphere(0, 0, 0, 5.0f);

  ofPopStyle();
  ofPopMatrix();
}

} // namespace scene
