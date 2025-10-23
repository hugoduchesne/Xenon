#include "TransformCommand.h"

#include "ofLog.h"
#include "scene/SceneManager.h"

namespace editor {

TransformCommand::TransformCommand(TransformType type,
                                   scene::SceneManager& sceneManager,
                                   const std::vector<scene::SceneObject*>& objects,
                                   const glm::vec3& delta)
    : type_(type), sceneManager_(sceneManager), delta_(delta) {
  // ✅ Sauvegarder les NOMS des objets et leurs états initiaux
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
  // ✅ Convertir les états initiaux (pointeurs → noms)
  for (auto* obj : objects) {
    objectNames_.push_back(obj->getName());
    auto it = initialStates.find(obj);
    if (it != initialStates.end()) {
      initialStates_[obj->getName()] = it->second;
    }
  }
}

void TransformCommand::execute() {
  // ✅ Retrouver les objets par leurs NOMS depuis SceneManager
  const auto& allObjects = sceneManager_.getObjects();

  for (const auto& objName : objectNames_) {
    // Chercher l'objet par son nom
    scene::SceneObject* obj = nullptr;
    for (const auto& objPtr : allObjects) {
      if (objPtr->getName() == objName) {
        obj = objPtr.get();
        break;
      }
    }

    if (!obj) {
      ofLogWarning("TransformCommand") << "Objet introuvable : " << objName;
      continue;
    }

    // Appliquer le delta depuis l'état initial
    auto it = initialStates_.find(objName);
    if (it != initialStates_.end()) {
      glm::vec3 newState = it->second + delta_;
      setObjectState(obj, newState);
    }
  }
}

void TransformCommand::undo() {
  // ✅ Retrouver les objets par leurs NOMS depuis SceneManager
  const auto& allObjects = sceneManager_.getObjects();

  for (const auto& objName : objectNames_) {
    // Chercher l'objet par son nom
    scene::SceneObject* obj = nullptr;
    for (const auto& objPtr : allObjects) {
      if (objPtr->getName() == objName) {
        obj = objPtr.get();
        break;
      }
    }

    if (!obj) {
      ofLogWarning("TransformCommand") << "Objet introuvable : " << objName;
      continue;
    }

    // Restaurer l'état initial
    auto it = initialStates_.find(objName);
    if (it != initialStates_.end()) {
      setObjectState(obj, it->second);
    }
  }
}

bool TransformCommand::merge(const Command* other) {
  // Tenter de caster vers TransformCommand
  auto* transformCmd = dynamic_cast<const TransformCommand*>(other);
  if (!transformCmd) {
    return false;
  }

  // Vérifier que c'est le même type de transformation
  if (transformCmd->type_ != type_) {
    return false;
  }

  // ✅ Vérifier que ce sont les mêmes objets (par NOMS)
  if (transformCmd->objectNames_.size() != objectNames_.size()) {
    return false;
  }

  for (size_t i = 0; i < objectNames_.size(); ++i) {
    if (transformCmd->objectNames_[i] != objectNames_[i]) {
      return false;
    }
  }

  // Fusion réussie : accumuler le delta
  // On garde initialStates_ intact (état avant la première transformation)
  // On met à jour delta_ pour inclure le delta de l'autre commande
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
