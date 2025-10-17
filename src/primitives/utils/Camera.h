/**
 * @file Camera.h
 * @brief Caméra 3D (Perspective / Orthographique)
 * @date 2025-01-12
 */

#pragma once

#include "Bounds3D.h"
#include "Object3D.h"
#include "ofCamera.h"

#include <algorithm>
#include <glm/glm.hpp>

namespace scene {

/**
 * @enum CameraType
 * @brief Type de projection de caméra
 */
enum class CameraType { PERSPECTIVE, ORTHOGRAPHIC };

/**
 * @class Camera
 * @brief Caméra 3D héritant d'Object3D ET ofCamera (multiple inheritance)
 *
 * @details Supporte projection perspective (FOV) et orthographique (size).
 * Fournit des méthodes pour lookAt, orbit, et calcul de matrices view/projection.
 *
 * Hérite de ofCamera pour compatibilité avec l'écosystème OpenFrameworks.
 * Synchronise les transformations entre Object3D (SceneNode) et ofCamera (ofNode).
 *
 * @note Multiple inheritance justifiée pour compatibilité native avec OF
 */
class Camera : public Object3D, public ofCamera {
public:
  explicit Camera(CameraType type = CameraType::PERSPECTIVE, const std::string& name = "Camera");

  // Implémentation des méthodes virtuelles
  void update(float deltaTime) override;
  void draw() const override;

  // Implémentation de Object3D::boundsLocal()
  scene::Bounds3D boundsLocal() const override;

  // Métadonnées de type (Lot F)
  std::string getTypeIcon() const override {
    return "Camera";
  }

  ofColor getTypeColor() const override {
    return ofColor::red;
  }

  // Synchronisation Object3D <-> ofCamera (pas de override car signatures différentes)
  void setPosition(float x, float y, float z);
  void setPosition(const glm::vec3& pos);

  // Note: getPosition() hérite de ofCamera (retourne glm::vec3)
  // On utilise getPosition3D() pour Object3D

  void setOrientation(const glm::quat& q);
  glm::quat getOrientationQuat() const;

  // Propriétés de la caméra
  CameraType getType() const {
    return type_;
  }

  void setType(CameraType type) {
    type_ = type;
  }

  // Projection (délègue à ofCamera pour éviter duplication)
  float getFOV() const {
    return ofCamera::getFov();
  }

  void setFOV(float fov) {
    ofCamera::setFov(std::clamp(fov, 1.0f, 179.0f));
  }

  float getNearClip() const {
    return ofCamera::getNearClip();
  }

  void setNearClip(float nearClip) {
    ofCamera::setNearClip(std::max(0.001f, nearClip));
  }

  float getFarClip() const {
    return ofCamera::getFarClip();
  }

  void setFarClip(float farClip) {
    ofCamera::setFarClip(std::max(getNearClip() + 0.001f, farClip));
  }

  // Orthographic
  float getOrthoSize() const {
    return orthoSize_;
  }

  void setOrthoSize(float size) {
    orthoSize_ = std::max(0.1f, size);
  }

  // Cible
  glm::vec3 getTarget() const {
    return target_;
  }

  void setTarget(const glm::vec3& target) {
    target_ = target;
  }

  // Matrices de transformation (utilise ofCamera directement)
  glm::mat4 getViewMatrix() const {
    return ofCamera::getModelViewMatrix();
  }

  glm::mat4 getProjectionMatrix(float aspectRatio) const;

  // Contrôles de caméra
  void lookAt(const glm::vec3& target);
  void orbit(const glm::vec3& center, float radius, float azimuth, float elevation);

  // Mouvement
  void moveForward(float distance);
  void moveRight(float distance);
  void moveUp(float distance);

  /**
   * @brief Focus la caméra sur une bounding box
   * @param bounds Bounding box à cadrer
   * @param padding Facteur de padding (1.2 = 20% d'espace autour)
   * @details Calcule distance nécessaire pour encadrer bounds dans la vue.
   *          - Perspective : ajuste distance via FOV
   *          - Orthographique : ajuste orthoSize
   * @pre bounds.isValid() == true
   * @note La direction de la caméra (lookAt) est préservée
   */
  void focusOnBounds(const scene::Bounds3D& bounds, float padding = 1.2f);

  /**
   * @brief Synchronise ofCamera depuis Object3D
   * @details Copie position/orientation de SceneNode vers ofNode
   */
  void syncOfCameraFromSceneNode();

  /**
   * @brief Obtient la projection orthographique comme matrice
   */
  glm::mat4 getOrthoProjectionMatrix(float aspectRatio) const;

  /**
   * @brief Override de ofCamera::begin() pour appliquer la projection correcte
   * @details Configure la projection selon type_ (PERSPECTIVE ou ORTHOGRAPHIC)
   */
  void begin(const ofRectangle& viewport) override;

private:
  CameraType type_;
  float orthoSize_ = 500.0f; // Taille pour ortho
  glm::vec3 target_ = glm::vec3(0, 0, 0);
};

} // namespace scene
