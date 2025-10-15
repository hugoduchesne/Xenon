#include "SceneNode.h"

#include <algorithm>
#include <glm/gtx/euler_angles.hpp>
#include <glm/gtx/matrix_decompose.hpp>
#include <stdexcept>


namespace scene {

SceneNode::SceneNode(const std::string& name) : name_(name) {}

SceneNode::~SceneNode() {
  // Détacher de parent si attaché
  if (parent_) {
    detachFromParent();
  }

  // Les enfants sont automatiquement détruits (unique_ptr)
  children_.clear();
}

// ========== Hiérarchie ==========

void SceneNode::addChild(std::unique_ptr<SceneNode> child) {
  if (!child) {
    throw std::invalid_argument("SceneNode::addChild: child cannot be null");
  }

  if (child->parent_) {
    throw std::invalid_argument("SceneNode::addChild: child already has a parent");
  }

  // Établir lien parent-enfant
  child->parent_ = this;
  child->markDirty();

  // Ajouter à la liste
  children_.push_back(std::move(child));
}

std::unique_ptr<SceneNode> SceneNode::removeChild(SceneNode* child) {
  if (!child) {
    return nullptr;
  }

  // Chercher l'enfant
  auto it = std::find_if(children_.begin(), children_.end(), [child](const std::unique_ptr<SceneNode>& node) {
    return node.get() == child;
  });

  if (it == children_.end()) {
    return nullptr; // Pas trouvé
  }

  // Détacher
  std::unique_ptr<SceneNode> removedChild = std::move(*it);
  children_.erase(it);

  removedChild->parent_ = nullptr;
  removedChild->markDirty();

  return removedChild;
}

void SceneNode::detachFromParent() {
  if (parent_) {
    parent_->removeChild(this);
  }
}

// ========== Transformations Locales ==========

void SceneNode::setLocalPosition(const glm::vec3& position) {
  if (localPosition_ != position) {
    localPosition_ = position;
    markDirty();
  }
}

void SceneNode::setLocalRotation(const glm::vec3& rotation) {
  if (localRotation_ != rotation) {
    localRotation_ = rotation;
    markDirty();
  }
}

void SceneNode::setLocalScale(const glm::vec3& scale) {
  if (localScale_ != scale) {
    localScale_ = scale;
    markDirty();
  }
}

// ========== Transformations Mondiales ==========

const glm::mat4& SceneNode::getWorldTransform() const {
  if (isDirty_) {
    // Calculer transform locale
    glm::mat4 localTransform = computeLocalTransform();

    // Combiner avec parent si existant
    if (parent_) {
      worldTransform_ = parent_->getWorldTransform() * localTransform;
    } else {
      worldTransform_ = localTransform;
    }

    isDirty_ = false;
  }

  return worldTransform_;
}

glm::vec3 SceneNode::getWorldPosition() const {
  const glm::mat4& world = getWorldTransform();
  return glm::vec3(world[3]); // Colonne 4 = translation
}

glm::vec3 SceneNode::getWorldRotation() const {
  const glm::mat4& world = getWorldTransform();

  // Extraire rotation (Euler angles)
  glm::vec3 scale;
  glm::quat rotation;
  glm::vec3 translation;
  glm::vec3 skew;
  glm::vec4 perspective;

  glm::decompose(world, scale, rotation, translation, skew, perspective);

  // Convertir quaternion → Euler XYZ
  return glm::eulerAngles(rotation);
}

glm::vec3 SceneNode::getWorldScale() const {
  const glm::mat4& world = getWorldTransform();

  // Extraire échelle
  glm::vec3 scale;
  glm::quat rotation;
  glm::vec3 translation;
  glm::vec3 skew;
  glm::vec4 perspective;

  glm::decompose(world, scale, rotation, translation, skew, perspective);

  return scale;
}

// ========== Dirty Flag ==========

void SceneNode::markDirty() {
  isDirty_ = true;

  // Propager aux enfants (récursif)
  for (auto& child : children_) {
    child->markDirty();
  }
}

// ========== Protected ==========

glm::mat4 SceneNode::computeLocalTransform() const {
  // Ordre : T * R * S
  glm::mat4 transform = glm::mat4(1.0f);

  // Translation
  transform = glm::translate(transform, localPosition_);

  // Rotation (Euler XYZ)
  transform = glm::rotate(transform, localRotation_.x, glm::vec3(1, 0, 0)); // X
  transform = glm::rotate(transform, localRotation_.y, glm::vec3(0, 1, 0)); // Y
  transform = glm::rotate(transform, localRotation_.z, glm::vec3(0, 0, 1)); // Z

  // Scale
  transform = glm::scale(transform, localScale_);

  return transform;
}

} // namespace scene
