#include "GroupNode.h"

#include "ofMain.h"

namespace scene {

GroupNode::GroupNode(const std::string& name) : SceneObject(name) {}

void GroupNode::update(float deltaTime) {
  // Mettre à jour tous les enfants
  for (const auto& child : getChildren()) {
    if (auto* sceneObj = dynamic_cast<SceneObject*>(child.get())) {
      sceneObj->update(deltaTime);
    }
  }
}

void GroupNode::draw() const {
  // Appliquer la transformation du groupe
  ofPushMatrix();

  glm::vec3 pos = getLocalPosition();
  glm::vec3 rot = getLocalRotation();
  glm::vec3 scale = getLocalScale();

  ofTranslate(pos);
  ofRotateXDeg(glm::degrees(rot.x));
  ofRotateYDeg(glm::degrees(rot.y));
  ofRotateZDeg(glm::degrees(rot.z));
  ofScale(scale);

  // Dessiner tous les enfants (qui appliqueront leurs transformations locales)
  for (const auto& child : getChildren()) {
    if (auto* sceneObj = dynamic_cast<SceneObject*>(child.get())) {
      sceneObj->draw();
    }
  }

  ofPopMatrix();
}

Bounds3D GroupNode::getBounds() const {
  Bounds3D result; // Invalide par défaut

  for (const auto& child : getChildren()) {
    // Si l'enfant est un GroupNode, récursion
    if (auto* groupChild = dynamic_cast<GroupNode*>(child.get())) {
      result.expandToInclude(groupChild->getBounds());
    }
    // Sinon, récupérer bounds de l'objet (TODO: adapter quand SceneObject aura getBounds())
    // Pour l'instant, on assume que les enfants directs ne sont que des GroupNode
  }

  return result;
}

bool GroupNode::hitTest(glm::vec2 worldPoint) const {
  // Transformer le point monde en point local au groupe
  glm::vec3 groupPos = getLocalPosition();
  glm::vec2 localPoint = worldPoint - glm::vec2(groupPos.x, groupPos.y);

  // ofLogNotice("GroupNode") << "hitTest - Groupe: " << getName() << ", worldPoint: (" << worldPoint.x << ",
  // "
  //                          << worldPoint.y << ")"
  //                          << ", groupPos: (" << groupPos.x << ", " << groupPos.y << ")"
  //                          << ", localPoint: (" << localPoint.x << ", " << localPoint.y << ")";

  // Tester tous les enfants avec le point local (ordre inverse = z-order)
  for (auto it = getChildren().rbegin(); it != getChildren().rend(); ++it) {
    const auto& child = *it;

    // Tester l'enfant (qu'il soit GroupNode ou SceneObject)
    if (auto* sceneObj = dynamic_cast<SceneObject*>(child.get())) {
      if (sceneObj->hitTest(localPoint)) {
        // ofLogNotice("GroupNode") << "Hit sur enfant : " << sceneObj->getName();
        return true;
      }
    }
  }

  return false;
}

} // namespace scene
