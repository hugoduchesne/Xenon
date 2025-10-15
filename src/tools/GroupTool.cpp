#include "GroupTool.h"

#include "scene/GroupNode.h"
#include "scene/SceneManager.h"
#include "scene/SelectionManager.h"

namespace tools {

GroupTool::GroupTool(scene::SceneManager& sceneManager, scene::SelectionManager& selectionManager)
    : Tool("Group"), sceneManager_(sceneManager), selectionManager_(selectionManager) {}

void GroupTool::onMouseDown(glm::vec2 screenPos, glm::vec2 worldPos, const core::Modifiers& mods) {
  // Pas d'interaction souris pour GroupTool
}

void GroupTool::onMouseMove(glm::vec2 worldPos, const core::Modifiers& mods) {
  // Pas d'interaction souris pour GroupTool
}

void GroupTool::onMouseUp(glm::vec2 worldPos, const core::Modifiers& mods) {
  // Pas d'interaction souris pour GroupTool
}

void GroupTool::update(float deltaTime) {
  // Rien à mettre à jour
}

void GroupTool::draw() {
  // Rien à dessiner
}

bool GroupTool::canCreateGroup() const {
  return selectionManager_.getSelectedObjects().size() >= 2;
}

scene::GroupNode* GroupTool::createGroupFromSelection() {
  if (!canCreateGroup()) {
    return nullptr;
  }

  // Récupérer les objets sélectionnés
  auto selectedObjects = selectionManager_.getSelectedObjects();

  // Calculer la position moyenne (centre du groupe)
  glm::vec3 avgPosition(0.0f);
  for (auto* obj : selectedObjects) {
    avgPosition += obj->getLocalPosition();
  }
  avgPosition /= static_cast<float>(selectedObjects.size());

  // Créer le groupe
  static int groupCounter = 1;
  std::string groupName = "Group_" + std::to_string(groupCounter++);
  auto group = std::make_unique<scene::GroupNode>(groupName);
  group->setLocalPosition(avgPosition);

  scene::GroupNode* groupPtr = group.get();

  // TODO: Ajouter le groupe à la scène et déplacer les objets sélectionnés comme enfants
  // Ceci nécessite d'adapter SceneManager pour supporter addChild()
  // Pour l'instant, on retourne juste le groupe créé

  // sceneManager_.addObject(std::move(group));

  // Pour chaque objet sélectionné :
  // - Retirer de la scène root
  // - Ajuster sa position locale (position -= avgPosition)
  // - Ajouter comme enfant du groupe

  // selectionManager_.clearSelection();
  // selectionManager_.select(groupPtr);

  return groupPtr;
}

bool GroupTool::dissolveGroup(scene::GroupNode* group) {
  if (!group) {
    return false;
  }

  // TODO: Implémenter dissolution
  // - Récupérer tous les enfants
  // - Calculer leur position mondiale
  // - Les retirer du groupe
  // - Les ajouter à la scène root avec position mondiale
  // - Supprimer le groupe

  return false;
}

} // namespace tools
