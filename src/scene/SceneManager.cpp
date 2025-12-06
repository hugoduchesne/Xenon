#include "SceneManager.h"

#include "GroupNode.h"
#include "Object2D.h"
#include "Object3D.h"

namespace scene {

// Object management (delegates to SceneGraph)

SceneObject* SceneManager::addObject(std::unique_ptr<SceneObject> object) {
  return sceneGraph_.addObject(std::move(object));
}

void SceneManager::removeObject(int index) {
  if (index >= 0 && index < static_cast<int>(sceneGraph_.size())) {
    sceneGraph_.removeObject(index);
    
    // Update selection index
    if (selectedIndex_ == index) {
      selectedIndex_ = -1;
    } else if (selectedIndex_ > index) {
      selectedIndex_--;
    }
    
    updateObjectIndices();
  }
}

void SceneManager::removeObject(SceneObject* object) {
  int index = sceneGraph_.findObjectIndex(object);
  if (index >= 0) {
    removeObject(index);
  }
}

std::unique_ptr<SceneObject> SceneManager::extractObject(SceneObject* obj) {
  int index = sceneGraph_.findObjectIndex(obj);
  
  // Update selection index
  if (selectedIndex_ == index) {
    selectedIndex_ = -1;
  } else if (selectedIndex_ > index) {
    selectedIndex_--;
  }

  auto ownership = sceneGraph_.extractObject(obj);
  
  if (ownership) {
    updateObjectIndices();
  }

  return ownership;
}

void SceneManager::clearObjects() {
  sceneGraph_.clear();
  selectedIndex_ = -1;
  activeCamera_ = nullptr;
}

// Selection management

void SceneManager::setSelected(int index) {
  // Deselect current
  if (selectedIndex_ >= 0 && selectedIndex_ < static_cast<int>(sceneGraph_.size())) {
    sceneGraph_.getObjectAt(selectedIndex_)->setSelected(false);
  }

  // Select new
  if (index < 0 || index >= static_cast<int>(sceneGraph_.size())) {
    selectedIndex_ = -1;
  } else {
    selectedIndex_ = index;
    sceneGraph_.getObjectAt(selectedIndex_)->setSelected(true);
  }
}

void SceneManager::setSelected(SceneObject* object) {
  int index = sceneGraph_.findObjectIndex(object);
  setSelected(index);
}

void SceneManager::clearSelection() {
  if (selectedIndex_ >= 0 && selectedIndex_ < static_cast<int>(sceneGraph_.size())) {
    sceneGraph_.getObjectAt(selectedIndex_)->setSelected(false);
  }
  selectedIndex_ = -1;
}

SceneObject* SceneManager::getSelectedObject() {
  return sceneGraph_.getObjectAt(selectedIndex_);
}

const SceneObject* SceneManager::getSelectedObject() const {
  return sceneGraph_.getObjectAt(selectedIndex_);
}

// Picking (delegates to PickingSystem)

int SceneManager::pickObject(glm::vec2 worldPoint) const {
  return PickingSystem::pickObject2D(sceneGraph_.getObjects(), worldPoint);
}

int SceneManager::pickObject3D(glm::vec2 screenPoint) const {
  if (!camera_) {
    return -1;
  }
  return PickingSystem::pickObject3D(sceneGraph_.getObjects(), screenPoint, *camera_);
}

int SceneManager::pickObject3D(glm::vec2 screenPoint,
                               const ofCamera& camera,
                               const ofRectangle& viewport) const {
  return PickingSystem::pickObject3D(sceneGraph_.getObjects(), screenPoint, camera, viewport);
}

// Update and rendering (delegates to SceneGraph)

void SceneManager::update(float deltaTime) {
  sceneGraph_.update(deltaTime);
}

void SceneManager::draw() {
  // NOTE: Camera transformation is applied by Application::draw()
  // NOTE: Lighting is managed centrally by Renderer
  sceneGraph_.draw();
}

void SceneManager::draw2D() {
  // Draw only 2D objects (Object2D instances)
  for (const auto& obj : sceneGraph_.getObjects()) {
    // Check if it's a 2D object (Object2D derives from Object3D, so check 2D first)
    if (dynamic_cast<scene::Object2D*>(obj.get())) {
      obj->draw();
    }
  }
}

void SceneManager::draw3D() {
  // Draw only 3D objects (Object3D instances that are NOT Object2D)
  for (const auto& obj : sceneGraph_.getObjects()) {
    // Check if it's a pure 3D object (not a 2D object)
    if (dynamic_cast<scene::Object3D*>(obj.get()) && !dynamic_cast<scene::Object2D*>(obj.get())) {
      obj->draw();
    }
  }
}

// Camera management

void SceneManager::setActiveCamera(int index) {
  if (auto* camera = dynamic_cast<Camera*>(sceneGraph_.getObjectAt(index))) {
    activeCamera_ = camera;
  }
}

std::vector<Light*> SceneManager::getLights() const {
  return sceneGraph_.getObjectsOfType<Light>();
}

// Utility methods

void SceneManager::updateObjectIndices() {
  // Index management - can be extended if needed
}

} // namespace scene
