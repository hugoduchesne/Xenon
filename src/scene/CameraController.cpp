#include "CameraController.h"

#include "ofConstants.h"
#include <algorithm>
#include <cmath>

namespace scene {

CameraController::CameraController(Camera* camera) : camera_(camera) {
  if (camera_) {
    // Initialiser depuis la caméra existante si fournie
    target_ = camera_->getTarget();
    glm::vec3 pos = camera_->getPosition3D();
    distance_ = glm::length(pos - target_);
  }
}

void CameraController::setTarget(const glm::vec3& target) {
  target_ = target;
  updateCameraFromOrbit();
}

void CameraController::setDistance(float distance) {
  distance_ = std::clamp(distance, 1.0f, 10000.0f);
  updateCameraFromOrbit();
}

void CameraController::syncFromCamera() {
  if (!camera_)
    return;

  // IMPORTANT : Synchroniser le target depuis la caméra
  target_ = camera_->getTarget();

  // Recalculer distance, azimuth et elevation depuis la position actuelle de la caméra
  glm::vec3 currentPos = camera_->getPosition3D();
  glm::vec3 toCamera = currentPos - target_;

  // Distance
  distance_ = glm::length(toCamera);
  if (distance_ < 0.001f) {
    distance_ = 100.0f; // Valeur par défaut si trop proche
    return;
  }

  // Direction normalisée
  glm::vec3 direction = toCamera / distance_;

  // Azimuth (rotation autour de Y, dans le plan XZ)
  // atan2(x, z) donne l'angle depuis l'axe Z positif
  azimuth_ = std::atan2(direction.x, direction.z);

  // Normaliser azimuth entre 0 et 2π
  if (azimuth_ < 0.0f)
    azimuth_ += 2.0f * PI;

  // Elevation (angle vertical)
  // asin(y) donne l'angle depuis le plan XZ
  elevation_ = std::asin(std::clamp(direction.y, -1.0f, 1.0f));

  ofLogNotice("CameraController::syncFromCamera")
      << "Synced: distance=" << distance_ << ", azimuth=" << glm::degrees(azimuth_)
      << "°, elevation=" << glm::degrees(elevation_) << "°";
}

void CameraController::orbit(float deltaAzimuth, float deltaElevation) {
  if (!camera_)
    return;

  // Mettre à jour les angles
  azimuth_ += deltaAzimuth;
  elevation_ += deltaElevation;

  // Normaliser azimuth entre 0 et 2π
  while (azimuth_ < 0.0f)
    azimuth_ += 2.0f * PI;
  while (azimuth_ > 2.0f * PI)
    azimuth_ -= 2.0f * PI;

  // Limiter elevation à ±89° pour éviter le gimbal lock
  const float maxElevation = glm::radians(89.0f);
  elevation_ = std::clamp(elevation_, -maxElevation, maxElevation);

  // Calculer la nouvelle position depuis les coordonnées sphériques
  float x = target_.x + distance_ * cos(elevation_) * sin(azimuth_);
  float y = target_.y + distance_ * sin(elevation_);
  float z = target_.z + distance_ * cos(elevation_) * cos(azimuth_);

  camera_->setPosition(glm::vec3(x, y, z));
  camera_->lookAt(target_);
}

void CameraController::pan(float deltaX, float deltaY) {
  if (!camera_)
    return;

  // Récupérer l'orientation actuelle de la caméra (depuis ofCamera/ofNode)
  ofCamera* ofCam = static_cast<ofCamera*>(camera_);
  glm::vec3 right = ofCam->getXAxis(); // Axe droit de la caméra
  glm::vec3 up = ofCam->getYAxis();    // Axe haut de la caméra

  // Calculer l'offset de déplacement dans le plan de la caméra
  glm::vec3 offset = right * deltaX + up * deltaY;

  // Déplacer à la fois le target ET la caméra du même offset
  // (pour maintenir la distance et l'orientation)
  target_ += offset;
  camera_->setPosition(camera_->getPosition3D() + offset);
  camera_->lookAt(target_);
}

void CameraController::zoom(float deltaDistance) {
  if (!camera_)
    return;

  // Comportement différent selon le type de caméra
  if (camera_->getType() == scene::CameraType::ORTHOGRAPHIC) {
    // ORTHOGRAPHIQUE : Ajuster orthoSize (zoom visuel)
    float currentSize = camera_->getOrthoSize();
    float newSize = currentSize + deltaDistance * 2.0f; // Facteur 2 pour sensibilité similaire
    newSize = std::clamp(newSize, 1.0f, 10000.0f);
    camera_->setOrthoSize(newSize);

    ofLogVerbose("CameraController::zoom") << "Ortho zoom: orthoSize=" << newSize;
  } else {
    // PERSPECTIVE : Déplacer la caméra (zoom physique)
    glm::vec3 camPos = camera_->getPosition3D();
    glm::vec3 direction = glm::normalize(camPos - target_);

    // Nouvelle distance (clamper pour éviter de passer à travers ou trop loin)
    distance_ -= deltaDistance;
    distance_ = std::clamp(distance_, 10.0f, 10000.0f);

    // Nouvelle position = target + direction * distance
    glm::vec3 newPos = target_ + direction * distance_;
    camera_->setPosition(newPos);
    camera_->lookAt(target_);

    ofLogVerbose("CameraController::zoom") << "Persp zoom: distance=" << distance_;
  }
}

void CameraController::setViewPreset(ViewPreset view) {
  if (!camera_)
    return;

  // Positionner la caméra directement selon la vue
  // En utilisant le système : X+ droite, Y+ haut, Z+ vers nous
  glm::vec3 newPos;
  glm::vec3 upVector = glm::vec3(0, 1, 0); // Up par défaut

  switch (view) {
  case ViewPreset::Front: // front
    newPos = target_ + glm::vec3(0, distance_, 0);
    upVector = glm::vec3(0, 0, -1);
    azimuth_ = 0.0f;
    elevation_ = 0.0f;
    break;

  case ViewPreset::Back: // back
    newPos = target_ + glm::vec3(0, -distance_, 0);
    upVector = glm::vec3(0, 0, 1);
    azimuth_ = glm::radians(180.0f);
    elevation_ = 0.0f;
    break;

  case ViewPreset::Bottom: // bottom
    newPos = target_ + glm::vec3(0, 0, distance_);
    upVector = glm::vec3(0, 1, 0);
    azimuth_ = 0.0f;
    elevation_ = glm::radians(-90.0f);
    break;

  case ViewPreset::Top: // top
    newPos = target_ + glm::vec3(0, 0, -distance_);
    upVector = glm::vec3(0, -1, 0);
    azimuth_ = 0.0f;
    elevation_ = glm::radians(90.0f);
    break;

  case ViewPreset::Left: // left
    newPos = target_ + glm::vec3(distance_, 0, 0);
    upVector = glm::vec3(0, 1, 0);
    azimuth_ = glm::radians(90.0f);
    elevation_ = 0.0f;
    break;

  case ViewPreset::Right: // right
    newPos = target_ + glm::vec3(-distance_, 0, 0);
    upVector = glm::vec3(0, 1, 0);
    azimuth_ = glm::radians(-90.0f);
    elevation_ = 0.0f;
    break;
  }

  // Positionner et orienter la caméra
  camera_->setPosition(newPos);

  // ofCamera::lookAt hérite de ofNode qui a lookAt(target, upVector)
  // On utilise directement la méthode d'ofCamera
  ofCamera* ofCam = static_cast<ofCamera*>(camera_);
  ofCam->lookAt(target_, upVector);

  // Mettre à jour la distance (utilisée par zoom et orbit)
  distance_ = glm::length(newPos - target_);
}

void CameraController::onMousePressed(int x, int y, int button, bool ctrlPressed, bool shiftPressed) {
  if (!mouseEnabled_)
    return;

  lastMousePos_ = glm::vec2(x, y);
  activeButton_ = button;
  ctrlPressed_ = ctrlPressed;
  shiftPressed_ = shiftPressed;
}

void CameraController::onMouseDragged(int x, int y, int button, bool ctrlPressed, bool shiftPressed) {
  if (!mouseEnabled_ || activeButton_ == -1)
    return;

  // Mettre à jour l'état des modificateurs
  ctrlPressed_ = ctrlPressed;
  shiftPressed_ = shiftPressed;

  glm::vec2 currentPos(x, y);
  glm::vec2 delta = currentPos - lastMousePos_;

  // Bouton 2 (droit) avec modificateurs
  if (activeButton_ == 2) {
    if (shiftPressed_) {
      // Shift + Clic droit = Zoom
      // Drag vertical : haut = zoom in, bas = zoom out (inversé pour Y-up)
      zoom(-delta.y * zoomSensitivity_ * 0.1f);
    } else {
      // Clic droit seul = Orbit (horizontal + vertical) - inversé pour Y-up
      orbit(delta.x * orbitSensitivity_, delta.y * orbitSensitivity_);
    }
  }
  // Bouton 1 (milieu) = Pan
  else if (activeButton_ == 1) {
    pan(-delta.x * panSensitivity_, -delta.y * panSensitivity_);
  }

  lastMousePos_ = currentPos;
}

void CameraController::onMouseScrolled(float scroll) {
  if (!mouseEnabled_)
    return;

  // Inverser le scroll pour Y-up (scroll up = zoom in)
  zoom(-scroll * zoomSensitivity_);
}

void CameraController::reset() {
  if (!camera_)
    return;

  target_ = glm::vec3(400, 300, 0);
  distance_ = 800.0f;
  azimuth_ = 0.0f;
  elevation_ = 0.3f;

  // Position initiale : vue en perspective depuis l'avant-droite
  float x = target_.x + distance_ * cos(elevation_) * sin(azimuth_);
  float y = target_.y + distance_ * sin(elevation_);
  float z = target_.z + distance_ * cos(elevation_) * cos(azimuth_);

  camera_->setPosition(glm::vec3(x, y, z));
  camera_->lookAt(target_);
}

void CameraController::updateCameraFromOrbit() {
  if (!camera_)
    return;

  // Cette fonction est maintenant un fallback pour les appels externes
  // Calculer position depuis coordonnées sphériques
  float x = target_.x + distance_ * cos(elevation_) * sin(azimuth_);
  float y = target_.y + distance_ * sin(elevation_);
  float z = target_.z + distance_ * cos(elevation_) * cos(azimuth_);

  camera_->setPosition(glm::vec3(x, y, z));
  camera_->lookAt(target_);
}

} // namespace scene
