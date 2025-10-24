#include "CameraManager.h"

#include "ofLog.h"

namespace scene {

CameraManager::CameraManager() {
  initializeCameras();
}

void CameraManager::initializeCameras() {
  // Caméra 0 : Perspective (vue 3/4 oblique, style Blender - Y-up)
  cameras_[0] = std::make_unique<Camera>(CameraType::PERSPECTIVE, "Camera 3"); // Au-dessus et en arrière
  cameras_[0]->lookAt(glm::vec3(0, 0, 0));
  cameras_[0]->setPosition(glm::vec3(900, 600, 800)); // Regarde le centre (sol)
  cameras_[0]->setFOV(60.0f);
  cameras_[0]->setNearClip(1.0f);
  cameras_[0]->setFarClip(10000.0f);

  ofLogNotice("CameraManager") << "Camera 0 position after setup: " << cameras_[0]->getPosition3D().x << ", "
                               << cameras_[0]->getPosition3D().y << ", " << cameras_[0]->getPosition3D().z;

  // Caméra 1 : Top (vue de dessus - Y-up)
  cameras_[1] = std::make_unique<Camera>(CameraType::ORTHOGRAPHIC, "Camera 4");
  cameras_[1]->setPosition(glm::vec3(0, 1000, 0)); // Au-dessus, sur axe Y
  cameras_[1]->lookAt(glm::vec3(0, 0, 0));         // Regarde vers le bas
  cameras_[1]->setOrthoSize(800.0f);

  // Caméra 2 : Front (vue de face - regarde vers +Z)
  cameras_[2] = std::make_unique<Camera>(CameraType::ORTHOGRAPHIC, "Camera 1");
  cameras_[2]->setPosition(glm::vec3(0, 200, -800)); // En face, sur axe -Z
  cameras_[2]->lookAt(glm::vec3(0, 0, 0));           // Regarde vers +Z
  cameras_[2]->setOrthoSize(800.0f);

  // Caméra 3 : Right (vue de droite - regarde vers -X)
  cameras_[3] = std::make_unique<Camera>(CameraType::ORTHOGRAPHIC, "Camera 2");
  cameras_[3]->setPosition(glm::vec3(800, 200, 0)); // À droite, sur axe +X
  cameras_[3]->lookAt(glm::vec3(0, 0, 0));          // Regarde vers -X
  cameras_[3]->setOrthoSize(800.0f);

  // Initialiser les contrôleurs APRÈS avoir défini les positions des caméras
  for (int i = 0; i < 4; ++i) {
    controllers_[i].setCamera(cameras_[i].get());

    // IMPORTANT: Synchroniser le contrôleur AVEC la position actuelle de la caméra
    // Cela évite que le contrôleur modifie la position de la caméra
    controllers_[i].syncFromCamera();

    ofLogNotice("CameraManager") << "Camera " << i
                                 << " position after controller setup: " << cameras_[i]->getPosition3D().x
                                 << ", " << cameras_[i]->getPosition3D().y << ", "
                                 << cameras_[i]->getPosition3D().z;
  }

  ofLogNotice("CameraManager") << "Initialized 4 cameras (Persp, Top, Front, Right) - Y-up";

  // Log des positions pour débogage
  for (int i = 0; i < 4; ++i) {
    glm::vec3 object3DPos = cameras_[i]->getPosition3D(); // Object3D position
    glm::vec3 ofCameraPos =
        static_cast<ofCamera*>(cameras_[i].get())->getPosition(); // ofCamera position (cast explicite)

    ofLogNotice("CameraManager") << "Camera " << i << " (" << cameras_[i]->getName() << ")";
    ofLogNotice("CameraManager") << "  Object3D position: " << object3DPos.x << ", " << object3DPos.y << ", "
                                 << object3DPos.z;
    ofLogNotice("CameraManager") << "  ofCamera position: " << ofCameraPos.x << ", " << ofCameraPos.y << ", "
                                 << ofCameraPos.z;

    if (glm::length(object3DPos - ofCameraPos) > 0.1f) {
      ofLogWarning("CameraManager") << "  ⚠️ POSITION MISMATCH DETECTED!";
    }
  }

  // Forcer une synchronisation finale pour s'assurer que les deux systèmes sont cohérents
  ofLogNotice("CameraManager") << "Forcing final synchronization...";
  for (int i = 0; i < 4; ++i) {
    cameras_[i]->syncOfCameraFromSceneNode();
  }
}

Camera* CameraManager::getCamera(int index) {
  if (index < 0 || index >= 4) {
    ofLogError("CameraManager") << "Invalid camera index: " << index;
    return cameras_[0].get(); // Fallback
  }
  return cameras_[index].get();
}

const Camera* CameraManager::getCamera(int index) const {
  if (index < 0 || index >= 4) {
    ofLogError("CameraManager") << "Invalid camera index: " << index;
    return cameras_[0].get();
  }
  return cameras_[index].get();
}

void CameraManager::setActiveCamera(int index) {
  if (index < 0 || index >= 4) {
    ofLogError("CameraManager") << "Invalid camera index: " << index;
    return;
  }

  activeIndex_ = index;
  ofLogNotice("CameraManager") << "Active camera: " << cameras_[index]->getName();
}

CameraController* CameraManager::getController(int index) {
  if (index < 0 || index >= 4) {
    ofLogError("CameraManager") << "Invalid controller index: " << index;
    return &controllers_[0];
  }
  return &controllers_[index];
}

void CameraManager::setupOrthoViews() {
  // Top (Y-up, regarde vers bas -Y)
  cameras_[1]->setPosition(glm::vec3(0, 1000, 0));
  cameras_[1]->lookAt(glm::vec3(0, 0, 0));
  cameras_[1]->setOrthoSize(800.0f);
  controllers_[1].setTarget(glm::vec3(0, 0, 0));
  controllers_[1].setDistance(1000.0f);

  // Front (regarde vers +Z)
  cameras_[2]->setPosition(glm::vec3(0, 200, -800));
  cameras_[2]->lookAt(glm::vec3(0, 200, 0));
  cameras_[2]->setOrthoSize(800.0f);
  controllers_[2].setTarget(glm::vec3(0, 200, 0));
  controllers_[2].setDistance(800.0f);

  // Right (regarde vers -X)
  cameras_[3]->setPosition(glm::vec3(800, 200, 0));
  cameras_[3]->lookAt(glm::vec3(0, 200, 0));
  cameras_[3]->setOrthoSize(800.0f);
  controllers_[3].setTarget(glm::vec3(0, 200, 0));
  controllers_[3].setDistance(800.0f);

  ofLogNotice("CameraManager") << "Ortho views configured - Y-up";
}

void CameraManager::update(float deltaTime) {
  // Mettre à jour toutes les caméras (pour synchronisation)
  for (auto& camera : cameras_) {
    camera->update(deltaTime);
  }
}

} // namespace scene
