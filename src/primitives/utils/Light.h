#pragma once

#include "Object3D.h"
#include "ofColor.h"

#include <algorithm>
#include <glm/glm.hpp>

namespace scene {

enum class LightType { DIRECTIONAL, POINT, SPOT };

class Light : public Object3D {
public:
  explicit Light(LightType type = LightType::POINT, const std::string& name = "Light");

  // Implémentation des méthodes virtuelles
  void update(float deltaTime) override;
  void draw() const override;

  // Métadonnées de type (Lot F)
  std::string getTypeIcon() const override {
    return "Light";
  }

  ofColor getTypeColor() const override {
    return ofColor::yellow;
  }

  // Propriétés de la lumière
  LightType getType() const {
    return type_;
  }

  void setType(LightType type) {
    type_ = type;
  }

  ofColor getLightColor() const {
    return lightColor_;
  }

  void setLightColor(const ofColor& color) {
    lightColor_ = color;
  }

  float getIntensity() const {
    return intensity_;
  }

  void setIntensity(float intensity) {
    intensity_ = std::max(0.0f, intensity);
  }

  // Propriétés spécifiques aux spots
  float getConeAngle() const {
    return coneAngle_;
  }

  void setConeAngle(float angle) {
    coneAngle_ = std::clamp(angle, 0.0f, 180.0f);
  }

  float getFalloff() const {
    return falloff_;
  }

  void setFalloff(float falloff) {
    falloff_ = std::max(0.0f, falloff);
  }

  // Direction pour les lumières directionnelles
  glm::vec3 getDirection() const {
    return direction_;
  }

  void setDirection(const glm::vec3& dir) {
    direction_ = glm::normalize(dir);
  }

private:
  LightType type_;
  ofColor lightColor_ = ofColor::white;
  float intensity_ = 1.0f;
  float coneAngle_ = 45.0f; // Pour les spots
  float falloff_ = 1.0f;
  glm::vec3 direction_ = glm::vec3(0, 0, -1); // Pour les lumières directionnelles
};

} // namespace scene
