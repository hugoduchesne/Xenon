#include "SceneObject.h"

namespace scene {

SceneObject::SceneObject(const std::string& name) : SceneNode(name) {}

// ========== API de Compatibilité 2D ==========

glm::vec2 SceneObject::getPosition() const {
  return glm::vec2(getLocalPosition().x, getLocalPosition().y);
}

void SceneObject::setPosition(glm::vec2 position) {
  glm::vec3 pos3D = getLocalPosition();
  pos3D.x = position.x;
  pos3D.y = position.y;
  setLocalPosition(pos3D);
}

float SceneObject::getRotation() const {
  return getLocalRotation().z;
}

void SceneObject::setRotation(float rotation) {
  glm::vec3 rot3D = getLocalRotation();
  rot3D.z = rotation;
  setLocalRotation(rot3D);
}

glm::vec2 SceneObject::getScale() const {
  return glm::vec2(getLocalScale().x, getLocalScale().y);
}

void SceneObject::setScale(glm::vec2 scale) {
  glm::vec3 scale3D = getLocalScale();
  scale3D.x = scale.x;
  scale3D.y = scale.y;
  setLocalScale(scale3D);
}

} // namespace scene
