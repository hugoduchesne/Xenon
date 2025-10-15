#pragma once

#include "SceneObject.h"
#include "ofColor.h"
#include "primitives/utils/Bounds3D.h"

#include <glm/glm.hpp>
#include <string>

namespace scene {

// Classe de base pour les objets 3D
class Object3D : public SceneObject {
public:
  explicit Object3D(const std::string& name = "Object3D");

  // Implémentation des méthodes virtuelles
  void update(float deltaTime) override;
  void draw() const override;
  bool hitTest(glm::vec2 worldPoint) const override;

  // Les méthodes 2D (getPosition/setPosition etc.) sont héritées de SceneObject

  // Propriétés 3D (délègue à SceneNode)
  glm::vec3 getPosition3D() const {
    return getLocalPosition();
  }

  void setPosition3D(const glm::vec3& pos) {
    setLocalPosition(pos);
  }

  glm::vec3 getRotation3D() const {
    return getLocalRotation();
  }

  void setRotation3D(const glm::vec3& rot) {
    setLocalRotation(rot);
  }

  glm::vec3 getScale3D() const {
    return getLocalScale();
  }

  void setScale3D(const glm::vec3& scale) {
    setLocalScale(scale);
  }

  // Matrice de transformation 3D
  glm::mat4 getTransformMatrix() const;

  // Bounding box
  virtual scene::Bounds3D boundsLocal() const = 0;
  virtual scene::Bounds3D boundsWorld() const;
  virtual void drawBounds(const ofColor& color = ofColor::cyan) const;

  // Propriétés de rendu
  ofColor getColor() const {
    return color_;
  }

  void setColor(const ofColor& color) {
    color_ = color;
  }

  bool isWireframe() const {
    return wireframe_;
  }

  void setWireframe(bool wireframe) {
    wireframe_ = wireframe;
  }

  // Matériau (pour les variants)
  float getShininess() const {
    return shininess_;
  }

  void setShininess(float shininess) {
    shininess_ = shininess;
  }

  ofColor getSpecularColor() const {
    return specularColor_;
  }

  void setSpecularColor(const ofColor& color) {
    specularColor_ = color;
  }

protected:
  // Note: Les transformations sont gérées par SceneNode (via getLocal*/setLocal*)
  // Plus besoin de position3D_, rotation3D_, scale3D_ dupliqués !

  ofColor color_ = ofColor::white;
  bool wireframe_ = false;

  // Propriétés de matériau
  float shininess_ = 32.0f;
  ofColor specularColor_ = ofColor::white;
};

} // namespace scene
