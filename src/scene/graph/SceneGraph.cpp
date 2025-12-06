#include "SceneGraph.h"

namespace scene {

SceneObject* SceneGraph::addObject(std::unique_ptr<SceneObject> object) {
  if (!object) {
    return nullptr;
  }

  SceneObject* ptr = object.get();
  objects_.push_back(std::move(object));
  return ptr;
}

void SceneGraph::removeObject(int index) {
  if (index >= 0 && index < static_cast<int>(objects_.size())) {
    objects_.erase(objects_.begin() + index);
  }
}

void SceneGraph::removeObject(SceneObject* object) {
  for (size_t i = 0; i < objects_.size(); ++i) {
    if (objects_[i].get() == object) {
      removeObject(static_cast<int>(i));
      return;
    }
  }
}

std::unique_ptr<SceneObject> SceneGraph::extractObject(SceneObject* obj) {
  auto it = std::find_if(objects_.begin(), objects_.end(),
                         [obj](const auto& ptr) { return ptr.get() == obj; });

  if (it == objects_.end()) {
    return nullptr;
  }

  std::unique_ptr<SceneObject> ownership = std::move(*it);
  objects_.erase(it);

  return ownership;
}

void SceneGraph::clear() {
  objects_.clear();
}

int SceneGraph::findObjectIndex(SceneObject* object) const {
  for (size_t i = 0; i < objects_.size(); ++i) {
    if (objects_[i].get() == object) {
      return static_cast<int>(i);
    }
  }
  return -1;
}

SceneObject* SceneGraph::getObjectAt(int index) const {
  if (index >= 0 && index < static_cast<int>(objects_.size())) {
    return objects_[index].get();
  }
  return nullptr;
}

void SceneGraph::update(float deltaTime) {
  for (auto& obj : objects_) {
    obj->update(deltaTime);
  }
}

void SceneGraph::draw() {
  for (auto& obj : objects_) {
    obj->draw();
  }
}

} // namespace scene
