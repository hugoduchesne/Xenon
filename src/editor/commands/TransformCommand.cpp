#include "TransformCommand.h"

#include "ofLog.h"
#include "scene/SceneManager.h"

namespace editor {

TransformCommand::TransformCommand(TransformType type,
                                   scene::SceneManager& sceneManager,
                                   const std::vector<scene::SceneObject*>& objects,
                                   const glm::vec3& delta)
    : type_(type), sceneManager_(sceneManager), delta_(delta) {
  // ✅ Save the NAMES of the objects and their initial states
  for (auto* obj : objects) {
    objectNames_.push_back(obj->getName());
    initialStates_[obj->getName()] = getObjectState(obj);
  }
}

TransformCommand::TransformCommand(TransformType type,
                                   scene::SceneManager& sceneManager,
                                   const std::vector<scene::SceneObject*>& objects,
                                   const std::unordered_map<scene::SceneObject*, glm::vec3>& initialStates,
                                   const glm::vec3& delta)
    : type_(type), sceneManager_(sceneManager), delta_(delta) {
  // ✅ Convert initial states (pointers → names)
  for (auto* obj : objects) {
    objectNames_.push_back(obj->getName());
    auto it = initialStates.find(obj);
    if (it != initialStates.end()) {
      initialStates_[obj->getName()] = it->second;
    }
  }
}

void TransformCommand::execute() {
  // Retrieve objects by their NAMES from SceneManager
  const auto& allObjects = sceneManager_.getObjects();

  for (const auto& objName : objectNames_) {
    // Search for object by name
    scene::SceneObject* obj = nullptr;
    for (const auto& objPtr : allObjects) {
      if (objPtr->getName() == objName) {
        obj = objPtr.get();
        break;
      }
    }

    if (!obj) {
      ofLogWarning("TransformCommand") << "Object not found: " << objName;
      continue;
    }

    // Apply delta from initial state
    auto it = initialStates_.find(objName);
    if (it != initialStates_.end()) {
      glm::vec3 newState = it->second + delta_;
      setObjectState(obj, newState);
    }
  }
}

void TransformCommand::undo() {
  // Retrieve objects by their NAMES from SceneManager
  const auto& allObjects = sceneManager_.getObjects();

  for (const auto& objName : objectNames_) {
    // Search for object by name
    scene::SceneObject* obj = nullptr;
    for (const auto& objPtr : allObjects) {
      if (objPtr->getName() == objName) {
        obj = objPtr.get();
        break;
      }
    }

    if (!obj) {
      ofLogWarning("TransformCommand") << "Object not found: " << objName;
      continue;
    }

    // Restore initial state
    auto it = initialStates_.find(objName);
    if (it != initialStates_.end()) {
      setObjectState(obj, it->second);
    }
  }
}

bool TransformCommand::merge(const Command* other) {
  // Attempt to cast to TransformCommand
  auto* transformCmd = dynamic_cast<const TransformCommand*>(other);
  if (!transformCmd) {
    return false;
  }

  // Check if it's the same type of transformation
  if (transformCmd->type_ != type_) {
    return false;
  }

  // ✅ Verify that these are the same objects (by NAMES)
  if (transformCmd->objectNames_.size() != objectNames_.size()) {
    return false;
  }

  for (size_t i = 0; i < objectNames_.size(); ++i) {
    if (transformCmd->objectNames_[i] != objectNames_[i]) {
      return false;
    }
  }

  // Successful merge: accumulate delta
  // Keep initialStates_ intact (state before first transformation)
  // Update delta_ to include the delta from other command
  delta_ += transformCmd->delta_;

  return true;
}

std::string TransformCommand::getLabel() const {
  std::string typeName = getTypeName();

  if (objectNames_.size() == 1) {
    return typeName + " " + objectNames_[0];
  } else {
    return typeName + " " + std::to_string(objectNames_.size()) + " objects";
  }
}

glm::vec3 TransformCommand::getObjectState(scene::SceneObject* obj) const {
  switch (type_) {
  case TransformType::Move:
    return obj->getLocalPosition();

  case TransformType::Rotate:
    return obj->getLocalRotation();

  case TransformType::Scale:
    return obj->getLocalScale();

  default:
    return glm::vec3(0.0f);
  }
}

void TransformCommand::setObjectState(scene::SceneObject* obj, const glm::vec3& state) {
  switch (type_) {
  case TransformType::Move:
    obj->setLocalPosition(state);
    break;

  case TransformType::Rotate:
    obj->setLocalRotation(state);
    break;

  case TransformType::Scale:
    obj->setLocalScale(state);
    break;
  }
}

std::string TransformCommand::getTypeName() const {
  switch (type_) {
  case TransformType::Move:
    return "Move";

  case TransformType::Rotate:
    return "Rotate";

  case TransformType::Scale:
    return "Scale";

  default:
    return "Transform";
  }
}

} // namespace editor
