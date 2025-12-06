#pragma once

#include "SceneObject.h"
#include "ofColor.h"
#include "primitives/utils/Bounds3D.h"

#include <glm/glm.hpp>
#include <memory>
#include <string>

// Forward declarations
namespace render {
class Texture;
}

namespace scene {

// Classe de base pour les objets 3D
class Object3D : public SceneObject {
public:
  explicit Object3D(const std::string& name = "Object3D");

  // Implémentation des méthodes virtuelles
  void update(float deltaTime) override;
  void draw() const override;
  bool hitTest(glm::vec2 worldPoint) const override;

  /**
   * @brief Teste si un rayon 3D intersecte l'objet (meilleur pour picking 3D)
   * @param rayOrigin Origine du rayon en coordonnées monde
   * @param rayDir Direction du rayon (normalisée) en coordonnées monde
   * @return true si le rayon intersecte la bounding box de l'objet
   * @note Utilise ray-box intersection pour un picking 3D précis
   */
  virtual bool hitTestRay(const glm::vec3& rayOrigin, const glm::vec3& rayDir) const;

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

  // Texture support (for textured 3D meshes)
  bool hasTexture() const {
    return texture_ != nullptr;
  }

  std::shared_ptr<render::Texture> getTexture() const {
    return texture_;
  }

  void setTexture(std::shared_ptr<render::Texture> texture) {
    texture_ = texture;
  }

  void clearTexture() {
    texture_ = nullptr;
  }

  // Reflection mapping (for environment reflections)
  float getReflectivity() const {
    return reflectivity_;
  }

  void setReflectivity(float reflectivity) {
    reflectivity_ = glm::clamp(reflectivity, 0.0f, 1.0f);
  }

protected:
  // Note: Les transformations sont gérées par SceneNode (via getLocal*/setLocal*)
  // Plus besoin de position3D_, rotation3D_, scale3D_ dupliqués !

  ofColor color_ = ofColor::white;
  bool wireframe_ = false;

  // Propriétés de matériau
  float shininess_ = 32.0f;
  ofColor specularColor_ = ofColor::white;

  // Texture (optional)
  std::shared_ptr<render::Texture> texture_;
  
  // Reflection mapping (0.0 = no reflection, 1.0 = full mirror)
  float reflectivity_ = 0.0f;
};

} // namespace scene
