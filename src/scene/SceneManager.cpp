#include "SceneManager.h"

#include "GroupNode.h"
#include "Object2D.h"
#include "Object3D.h"

namespace scene {

// Gestion des objets polymorphes
SceneObject* SceneManager::addObject(std::unique_ptr<SceneObject> object) {
  if (!object) {
    return nullptr;
  }

  SceneObject* ptr = object.get();
  objects_.push_back(std::move(object));
  return ptr;
}

void SceneManager::removeObject(int index) {
  if (index >= 0 && index < (int) objects_.size()) {
    objects_.erase(objects_.begin() + index);
    if (selectedIndex_ == index) {
      selectedIndex_ = -1;
    } else if (selectedIndex_ > index) {
      selectedIndex_--;
    }
    updateObjectIndices();
  }
}

void SceneManager::removeObject(SceneObject* object) {
  for (size_t i = 0; i < objects_.size(); ++i) {
    if (objects_[i].get() == object) {
      removeObject((int) i);
      return;
    }
  }
}

std::unique_ptr<SceneObject> SceneManager::extractObject(SceneObject* obj) {
  auto it =
      std::find_if(objects_.begin(), objects_.end(), [obj](const auto& ptr) { return ptr.get() == obj; });

  if (it == objects_.end()) {
    return nullptr;
  }

  // Mettre à jour selectedIndex_ si nécessaire
  int index = static_cast<int>(std::distance(objects_.begin(), it));
  if (selectedIndex_ == index) {
    selectedIndex_ = -1;
  } else if (selectedIndex_ > index) {
    selectedIndex_--;
  }

  // Extraire l'objet
  std::unique_ptr<SceneObject> ownership = std::move(*it);
  objects_.erase(it);

  updateObjectIndices();

  return ownership;
}

void SceneManager::clearObjects() {
  objects_.clear();
  selectedIndex_ = -1;
  activeCamera_ = nullptr;
}

// Méthodes supprimées - utilisation du nouveau système polymorphe

// Sélection
void SceneManager::setSelected(int index) {
  if (index < 0 || index >= (int) objects_.size()) {
    selectedIndex_ = -1;
  } else {
    selectedIndex_ = index;
    if (selectedIndex_ >= 0) {
      objects_[selectedIndex_]->setSelected(true);
    }
  }
}

void SceneManager::setSelected(SceneObject* object) {
  for (size_t i = 0; i < objects_.size(); ++i) {
    if (objects_[i].get() == object) {
      setSelected(i);
      return;
    }
  }
  clearSelection();
}

void SceneManager::clearSelection() {
  if (selectedIndex_ >= 0 && selectedIndex_ < (int) objects_.size()) {
    objects_[selectedIndex_]->setSelected(false);
  }
  selectedIndex_ = -1;
}

SceneObject* SceneManager::getSelectedObject() {
  if (selectedIndex_ >= 0 && selectedIndex_ < (int) objects_.size()) {
    return objects_[selectedIndex_].get();
  }
  return nullptr;
}

const SceneObject* SceneManager::getSelectedObject() const {
  if (selectedIndex_ >= 0 && selectedIndex_ < (int) objects_.size()) {
    return objects_[selectedIndex_].get();
  }
  return nullptr;
}

// Méthodes supprimées - utilisation du nouveau système polymorphe

// Picking
int SceneManager::pickObject(glm::vec2 worldPoint) const {
  // Note: worldPoint est déjà en coordonnées monde (converti par screenToWorld)
  // Pas besoin de soustraire l'offset ici

  // Top-most: parcours à l'envers
  for (int i = (int) objects_.size() - 1; i >= 0; --i) {
    if (objects_[i]->hitTest(worldPoint)) {
      return i;
    }
  }
  return -1;
}

// Picking 3D avec projection sur le plan Z de chaque objet
int SceneManager::pickObject3D(glm::vec2 screenPoint) const {
  if (!camera_)
    return -1;

  // Top-most: parcours à l'envers
  for (int i = (int) objects_.size() - 1; i >= 0; --i) {
    auto* obj = objects_[i].get();

    // ofLogNotice("SceneManager") << "pickObject3D - Test objet " << i << ": " << obj->getName();

    // Utiliser hitTest3D pour les objets 2D
    if (auto* obj2D = dynamic_cast<Object2D*>(obj)) {
      // ofLogNotice("SceneManager") << "  -> Object2D, test hitTest3D";
      if (obj2D->hitTest3D(screenPoint, *camera_, ofGetCurrentViewport())) {
        // ofLogNotice("SceneManager") << "  -> HIT !";
        return i;
      }
    } else if (auto* obj3D = dynamic_cast<Object3D*>(obj)) {
      // ofLogNotice("SceneManager") << "  -> Object3D, test ray-casting";
      // Pour les objets 3D, utiliser la logique classique pour l'instant
      glm::vec3 objPos3D = obj3D->getPosition3D();

      // Projeter le point écran sur le plan Z de l'objet
      glm::vec3 nearPoint = camera_->screenToWorld(glm::vec3(screenPoint.x, screenPoint.y, 0));
      glm::vec3 farPoint = camera_->screenToWorld(glm::vec3(screenPoint.x, screenPoint.y, 1));
      glm::vec3 rayDir = glm::normalize(farPoint - nearPoint);
      glm::vec3 rayOrigin = nearPoint;

      if (std::abs(rayDir.z) > 0.0001f) {
        float t = (objPos3D.z - rayOrigin.z) / rayDir.z;
        glm::vec3 intersection = rayOrigin + t * rayDir;
        glm::vec2 worldPoint = glm::vec2(intersection.x, intersection.y);

        if (obj->hitTest(worldPoint)) {
          // ofLogNotice("SceneManager") << "  -> HIT !";
          return i;
        }
      }
    } else {
      // Autres types (GroupNode, etc.) - utiliser projection sur plan Z=0
      // ofLogNotice("SceneManager") << "  -> Autre type (GroupNode?), test ray-casting plan Z";
      glm::vec3 nearPoint = camera_->screenToWorld(glm::vec3(screenPoint.x, screenPoint.y, 0));
      glm::vec3 farPoint = camera_->screenToWorld(glm::vec3(screenPoint.x, screenPoint.y, 1));
      glm::vec3 rayDir = glm::normalize(farPoint - nearPoint);
      glm::vec3 rayOrigin = nearPoint;

      // Plan Z = position Z de l'objet (ou 0 par défaut)
      glm::vec3 objPos = obj->getLocalPosition();
      float planeZ = objPos.z;

      if (std::abs(rayDir.z) > 0.0001f) {
        float t = (planeZ - rayOrigin.z) / rayDir.z;
        glm::vec3 intersection = rayOrigin + t * rayDir;
        glm::vec2 worldPoint = glm::vec2(intersection.x, intersection.y);

        // ofLogNotice("SceneManager") << "  -> Test hitTest avec worldPoint: (" << worldPoint.x << ", "
        //                             << worldPoint.y << ")";
        if (obj->hitTest(worldPoint)) {
          // ofLogNotice("SceneManager") << "  -> HIT !";
          return i;
        }
      }
    }
  }
  return -1;
}

// Picking 3D avec caméra spécifique (pour multi-view)
int SceneManager::pickObject3D(glm::vec2 screenPoint,
                               const ofCamera& camera,
                               const ofRectangle& viewport) const {
  // Parcourir les objets en ordre inverse (top-most en premier)
  for (int i = (int) objects_.size() - 1; i >= 0; --i) {
    auto* obj = objects_[i].get();

    if (auto* obj2D = dynamic_cast<Object2D*>(obj)) {
      if (obj2D->hitTest3D(screenPoint, camera, viewport)) {
        return i;
      }
    } else if (auto* groupNode = dynamic_cast<GroupNode*>(obj)) {
      // ✅ Pour les GroupNode, utiliser ray-box intersection 3D
      glm::vec3 nearPoint = camera.screenToWorld(glm::vec3(screenPoint.x, screenPoint.y, 0), viewport);
      glm::vec3 farPoint = camera.screenToWorld(glm::vec3(screenPoint.x, screenPoint.y, 1), viewport);
      glm::vec3 rayDir = glm::normalize(farPoint - nearPoint);
      glm::vec3 rayOrigin = nearPoint;

      if (groupNode->hitTestRay(rayOrigin, rayDir)) {
        return i;
      }
    } else if (auto* obj3D = dynamic_cast<Object3D*>(obj)) {
      // ✅ Pour les Object3D, utiliser ray-box intersection 3D
      glm::vec3 nearPoint = camera.screenToWorld(glm::vec3(screenPoint.x, screenPoint.y, 0), viewport);
      glm::vec3 farPoint = camera.screenToWorld(glm::vec3(screenPoint.x, screenPoint.y, 1), viewport);
      glm::vec3 rayDir = glm::normalize(farPoint - nearPoint);
      glm::vec3 rayOrigin = nearPoint;

      if (obj3D->hitTestRay(rayOrigin, rayDir)) {
        return i;
      }
    } else {
      // Autres types - utiliser projection sur plan Z=0 (AVEC viewport)
      glm::vec3 nearPoint = camera.screenToWorld(glm::vec3(screenPoint.x, screenPoint.y, 0), viewport);
      glm::vec3 farPoint = camera.screenToWorld(glm::vec3(screenPoint.x, screenPoint.y, 1), viewport);
      glm::vec3 rayDir = glm::normalize(farPoint - nearPoint);
      glm::vec3 rayOrigin = nearPoint;

      // Plan Z = position Z de l'objet (ou 0 par défaut)
      glm::vec3 objPos = obj->getLocalPosition();
      float planeZ = objPos.z;

      if (std::abs(rayDir.z) > 0.0001f) {
        float t = (planeZ - rayOrigin.z) / rayDir.z;
        glm::vec3 intersection = rayOrigin + t * rayDir;
        glm::vec2 worldPoint = glm::vec2(intersection.x, intersection.y);

        if (obj->hitTest(worldPoint)) {
          return i;
        }
      }
    }
  }
  return -1;
}

// Méthode supprimée - utilisation de pickObject() à la place

// Mise à jour et rendu
void SceneManager::update(float deltaTime) {
  for (auto& obj : objects_) {
    obj->update(deltaTime);
  }
}

void SceneManager::draw() {
  // Note: La transformation de la caméra est maintenant appliquée par Application::draw()

  if (lightingEnabled_) {
    setupLighting();
  }

  for (auto& obj : objects_) {
    obj->draw();
  }

  if (lightingEnabled_) {
    ofDisableLighting();
  }
}

// Gestion des caméras
void SceneManager::setActiveCamera(int index) {
  if (index >= 0 && index < (int) objects_.size()) {
    if (auto* camera = dynamic_cast<Camera*>(objects_[index].get())) {
      activeCamera_ = camera;
    }
  }
}

std::vector<Light*> SceneManager::getLights() const {
  return getObjectsOfType<Light>();
}

// Demo method removed - now handled in Application::createDemoScene()

// Méthodes utilitaires
void SceneManager::updateObjectIndices() {
  // Mise à jour des indices après suppression
  // Cette méthode peut être étendue si nécessaire
}

void SceneManager::setupLighting() {
  ofEnableLighting();

  // Configurer les lumières
  auto lights = getLights();
  for (size_t i = 0; i < lights.size() && i < 8; ++i) { // OpenGL limite à 8 lumières
    auto* light = lights[i];
    if (light->isVisible()) {
      // Configuration spécifique selon le type de lumière
      // Cette partie nécessiterait une intégration plus poussée avec OpenGL
    }
  }
}

} // namespace scene
