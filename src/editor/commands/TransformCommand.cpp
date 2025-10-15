#include "TransformCommand.h"

#include "ofLog.h"

namespace editor {

TransformCommand::TransformCommand(TransformType type,
                                   const std::vector<scene::SceneObject*>& objects,
                                   const glm::vec3& delta)
    : type_(type), objects_(objects), delta_(delta) {
  // Sauvegarder l'état initial de chaque objet (depuis état actuel - DEPRECATED)
  for (auto* obj : objects_) {
    initialStates_[obj] = getObjectState(obj);
  }
}

TransformCommand::TransformCommand(TransformType type,
                                   const std::vector<scene::SceneObject*>& objects,
                                   const std::unordered_map<scene::SceneObject*, glm::vec3>& initialStates,
                                   const glm::vec3& delta)
    : type_(type), objects_(objects), initialStates_(initialStates), delta_(delta) {
  // États initiaux déjà fournis explicitement
}

void TransformCommand::execute() {
  // Appliquer le delta à chaque objet depuis son état initial
  for (auto* obj : objects_) {
    auto it = initialStates_.find(obj);
    if (it != initialStates_.end()) {
      glm::vec3 newState = it->second + delta_;
      setObjectState(obj, newState);
    }
  }
}

void TransformCommand::undo() {
  // Restaurer l'état initial de chaque objet
  for (auto* obj : objects_) {
    auto it = initialStates_.find(obj);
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

  // Vérifier que ce sont les mêmes objets
  if (transformCmd->objects_.size() != objects_.size()) {
    return false;
  }

  for (size_t i = 0; i < objects_.size(); ++i) {
    if (transformCmd->objects_[i] != objects_[i]) {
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

  if (objects_.size() == 1) {
    return typeName + " " + objects_[0]->getName();
  } else {
    return typeName + " " + std::to_string(objects_.size()) + " objects";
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
