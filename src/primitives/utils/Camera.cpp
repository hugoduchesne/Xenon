#include "Camera.h"

#include "ofMain.h"

#include <algorithm>

namespace scene {

Camera::Camera(CameraType type, const std::string& name) : Object3D(name), ofCamera(), type_(type) {
  // Configuration par défaut - position initiale
  glm::vec3 defaultPos(0, 0, 500);
  setPosition3D(defaultPos);
  ofCamera::setPosition(defaultPos);

  // Setup projection
  if (type_ == CameraType::PERSPECTIVE) {
    ofCamera::setFov(60.0f);
    ofCamera::setNearClip(1.0f);
    ofCamera::setFarClip(10000.0f);
  } else {
    ofCamera::setNearClip(1.0f);
    ofCamera::setFarClip(10000.0f);
  }
}

void Camera::update(float deltaTime) {
  Object3D::update(deltaTime);

  // Synchroniser ofCamera avec Object3D (SceneNode)
  syncOfCameraFromSceneNode();
}

void Camera::draw() const {
  if (!visible_)
    return;

  ofPushMatrix();
  ofPushStyle();

  // Appliquer la transformation depuis SceneNode
  glm::vec3 pos = getLocalPosition();
  glm::vec3 rot = getLocalRotation(); // En radians

  ofTranslate(pos);
  ofRotateXDeg(glm::degrees(rot.x));
  ofRotateYDeg(glm::degrees(rot.y));
  ofRotateZDeg(glm::degrees(rot.z));

  // Dessiner une représentation visuelle de la caméra
  ofSetColor(ofColor::cyan);
  ofSetLineWidth(2.0f);

  // Corps de la caméra
  ofDrawBox(0, 0, 0, 20, 15, 30);

  // Objectif
  ofSetColor(ofColor::darkGray);
  ofDrawCylinder(0, 0, -20, 8, 10);

  // Direction de vue
  ofSetColor(ofColor::red);
  ofSetLineWidth(3.0f);
  ofDrawArrow(glm::vec3(0), glm::vec3(0, 0, -50), 5.0f);

  ofPopStyle();
  ofPopMatrix();
}

scene::Bounds3D Camera::boundsLocal() const {
  // Caméra sans volume physique (point)
  return scene::Bounds3D();
}

// ========== Synchronisation Object3D <-> ofCamera ==========

void Camera::setPosition(float x, float y, float z) {
  setPosition(glm::vec3(x, y, z));
}

void Camera::setPosition(const glm::vec3& pos) {
  // Mettre à jour Object3D (SceneNode)
  Object3D::setPosition3D(pos);

  // Mettre à jour ofCamera (ofNode)
  ofCamera::setPosition(pos);

  // Forcer la synchronisation pour s'assurer que les deux systèmes sont cohérents
  syncOfCameraFromSceneNode();
}

// Note: getPosition() hérite de ofCamera::getPosition()
// Pour Object3D, on utilise getPosition3D() qui retourne getLocalPosition()

void Camera::setOrientation(const glm::quat& q) {
  // Appliquer sur ofCamera
  ofCamera::setOrientation(q);

  // Convertir quaternion en euler pour Object3D
  glm::vec3 euler = glm::eulerAngles(q);
  Object3D::setRotation3D(euler);
}

glm::quat Camera::getOrientationQuat() const {
  // Retourner depuis ofCamera
  return ofCamera::getGlobalOrientation();
}

void Camera::syncOfCameraFromSceneNode() {
  // Synchroniser position
  glm::vec3 object3DPos = Object3D::getPosition3D();
  glm::vec3 ofCameraPos = ofCamera::getPosition();

  // Log si les positions diffèrent
  if (glm::length(object3DPos - ofCameraPos) > 0.1f) {
    ofLogNotice("Camera::syncOfCameraFromSceneNode")
        << "Syncing positions - Object3D: " << object3DPos.x << ", " << object3DPos.y << ", " << object3DPos.z
        << " -> ofCamera: " << ofCameraPos.x << ", " << ofCameraPos.y << ", " << ofCameraPos.z;
  }

  ofCamera::setPosition(object3DPos);

  // Synchroniser orientation (depuis euler vers quaternion)
  glm::vec3 euler = Object3D::getRotation3D();
  glm::quat q = glm::quat(euler);
  ofCamera::setOrientation(q);
}

// ========== Projection ==========

glm::mat4 Camera::getProjectionMatrix(float aspectRatio) const {
  if (type_ == CameraType::PERSPECTIVE) {
    return glm::perspective(glm::radians(getFOV()), aspectRatio, getNearClip(), getFarClip());
  } else {
    return getOrthoProjectionMatrix(aspectRatio);
  }
}

glm::mat4 Camera::getOrthoProjectionMatrix(float aspectRatio) const {
  float halfSize = orthoSize_ / 2.0f;
  return glm::ortho(
      -halfSize * aspectRatio, halfSize * aspectRatio, -halfSize, halfSize, getNearClip(), getFarClip());
}

void Camera::lookAt(const glm::vec3& target) {
  target_ = target;

  // Utiliser ofCamera::lookAt avec vecteur up inversé
  // Note: openFrameworks semble utiliser -Y comme up par défaut
  ofCamera::lookAt(target, glm::vec3(0, -1, 0));

  // Synchroniser avec Object3D
  glm::quat q = ofCamera::getOrientationQuat();
  glm::vec3 euler = glm::eulerAngles(q);
  Object3D::setRotation3D(euler);

  // Forcer la synchronisation pour s'assurer que les deux systèmes sont cohérents
  syncOfCameraFromSceneNode();
}

void Camera::orbit(const glm::vec3& center, float radius, float azimuth, float elevation) {
  // Position orbitale
  float x = center.x + radius * cos(elevation) * sin(azimuth);
  float y = center.y + radius * sin(elevation);
  float z = center.z + radius * cos(elevation) * cos(azimuth);

  setPosition3D(glm::vec3(x, y, z));
  lookAt(center);
}

void Camera::moveForward(float distance) {
  glm::vec3 currentPos = getPosition3D();
  glm::vec3 forward = glm::normalize(target_ - currentPos);
  setPosition3D(currentPos + forward * distance);
}

void Camera::moveRight(float distance) {
  glm::vec3 currentPos = getPosition3D();
  glm::vec3 forward = glm::normalize(target_ - currentPos);
  glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0, 1, 0)));
  setPosition3D(currentPos + right * distance);
}

void Camera::moveUp(float distance) {
  glm::vec3 currentPos = getPosition3D();
  setPosition3D(currentPos + glm::vec3(0, distance, 0));
}

void Camera::focusOnBounds(const scene::Bounds3D& bounds, float padding) {
  // Vérification : bounds valides
  if (!bounds.isValid()) {
    ofLogWarning("Camera::focusOnBounds") << "Bounds invalides, focus annulé";
    return;
  }

  // 1. Calculer centre de la bounding box
  glm::vec3 center = bounds.center();

  // 2. Calculer rayon de la sphère englobante
  float radius = glm::length(bounds.size()) / 2.0f;

  // Si rayon trop petit (objet point), définir un minimum
  if (radius < 0.1f) {
    radius = 10.0f; // Défaut pour petits objets
  }

  // 3. Calculer direction depuis le nouveau centre vers la position actuelle
  glm::vec3 currentPos = getPosition3D();
  glm::vec3 toCamera = currentPos - center; // Du centre vers la caméra actuelle

  glm::vec3 direction;
  if (glm::length(toCamera) > 0.001f) {
    // Normaliser la direction existante
    direction = glm::normalize(toCamera);
  } else {
    // Si trop proche du centre, utiliser direction par défaut (vue diagonale)
    direction = glm::normalize(glm::vec3(1.0f, 1.0f, 1.0f));
  }

  // 4. Calculer distance nécessaire pour encadrer
  float distance;
  if (type_ == CameraType::PERSPECTIVE) {
    // Distance = radius / tan(FOV/2) * padding
    float fovRadians = glm::radians(getFOV());
    distance = radius / glm::tan(fovRadians / 2.0f) * padding;

    // Clamp distance pour éviter near/far clip issues
    distance = glm::clamp(distance, getNearClip() * 2.0f, getFarClip() * 0.8f);
  } else {
    // Orthographique : ajuster orthoSize
    orthoSize_ = radius * 2.0f * padding;
    distance = 500.0f; // Distance fixe pour ortho (n'affecte pas la vue)
  }

  // 5. Positionner caméra
  glm::vec3 newPos = center + direction * distance;
  setPosition3D(newPos);
  lookAt(center);

  ofLogNotice("Camera::focusOnBounds")
      << "Focus sur bounds : center=" << center << ", radius=" << radius << ", distance=" << distance;
}

void Camera::begin(const ofRectangle& viewport) {
  // Push matrices pour équilibrer avec end()
  ofPushView();

  // Calculer aspect ratio depuis viewport
  float aspectRatio = viewport.width / viewport.height;

  // Appliquer matrice de projection selon le type
  ofSetMatrixMode(OF_MATRIX_PROJECTION);
  ofLoadIdentityMatrix();

  if (type_ == CameraType::PERSPECTIVE) {
    // Projection perspective
    float fov = getFOV();
    float nearClip = getNearClip();
    float farClip = getFarClip();
    glm::mat4 perspectiveMatrix = glm::perspective(glm::radians(fov), aspectRatio, nearClip, farClip);
    ofLoadMatrix(perspectiveMatrix);
  } else {
    // Projection orthographique
    glm::mat4 orthoMatrix = getOrthoProjectionMatrix(aspectRatio);
    ofLoadMatrix(orthoMatrix);
  }

  // Appliquer matrice de vue
  ofSetMatrixMode(OF_MATRIX_MODELVIEW);

  // Forcer la synchronisation avant d'appliquer la matrice de vue
  syncOfCameraFromSceneNode();

  ofLoadMatrix(getModelViewMatrix());
}

} // namespace scene
