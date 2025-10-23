#include "GroupCommand.h"

#include "ofLog.h"
#include "scene/SceneManager.h"


namespace editor {

GroupCommand::GroupCommand(scene::GroupManager& groupManager,
                           scene::SceneManager& sceneManager,
                           scene::SelectionManager& selectionManager,
                           const std::vector<scene::SceneObject*>& objectsToGroup)
    : groupManager_(groupManager), sceneManager_(sceneManager), selectionManager_(selectionManager) {
  // Sauvegarder les noms au lieu des pointeurs
  for (auto* obj : objectsToGroup) {
    objectNames_.push_back(obj->getName());
  }

  if (objectNames_.size() < 2) {
    ofLogWarning("GroupCommand") << "Moins de 2 objets à grouper";
  }
}

void GroupCommand::execute() {
  if (objectNames_.size() < 2) {
    ofLogWarning("GroupCommand") << "Impossible de grouper moins de 2 objets";
    return;
  }

  // ✅ CORRECTION : Restaurer la sélection depuis les noms stockés
  std::vector<scene::SceneObject*> objectsToGroup;
  const auto& allObjects = sceneManager_.getObjects();

  for (const auto& name : objectNames_) {
    for (const auto& objPtr : allObjects) {
      if (objPtr->getName() == name) {
        objectsToGroup.push_back(objPtr.get());
        break;
      }
    }
  }

  if (objectsToGroup.size() < 2) {
    ofLogWarning("GroupCommand") << "Impossible de trouver les objets à grouper";
    return;
  }

  // Sélectionner les objets à grouper
  selectionManager_.clearSelection();
  for (auto* obj : objectsToGroup) {
    selectionManager_.select(obj, true);
  }

  // Créer le groupe via GroupManager (utilise la sélection courante)
  auto* createdGroup = groupManager_.groupSelectedObjects();

  if (createdGroup) {
    groupName_ = createdGroup->getName();
    ofLogVerbose("GroupCommand") << "Groupe créé : " << groupName_;
  } else {
    ofLogError("GroupCommand") << "Échec de la création du groupe";
  }
}

void GroupCommand::undo() {
  if (groupName_.empty()) {
    ofLogWarning("GroupCommand") << "Impossible d'annuler : pas de nom de groupe";
    return;
  }

  // ✅ CORRECTION : Retrouver le groupe par son nom dans TOUTE la scène (pas juste la sélection)
  const auto& allObjects = sceneManager_.getObjects();
  scene::GroupNode* groupToUngroup = nullptr;

  for (const auto& objPtr : allObjects) {
    if (auto* group = dynamic_cast<scene::GroupNode*>(objPtr.get())) {
      if (group->getName() == groupName_) {
        groupToUngroup = group;
        break;
      }
    }
  }

  if (!groupToUngroup) {
    ofLogWarning("GroupCommand") << "Impossible de trouver le groupe à dégrouper : " << groupName_;
    return;
  }

  // Dégrouper via GroupManager (qui restaure les objets)
  bool success = groupManager_.ungroupObjects(groupToUngroup);

  if (success) {
    ofLogVerbose("GroupCommand") << "Groupe dissout";
  } else {
    ofLogError("GroupCommand") << "Échec du dégroupement";
  }
}

std::string GroupCommand::getLabel() const {
  if (!groupName_.empty()) {
    return "Group " + std::to_string(objectNames_.size()) + " objects → " + groupName_;
  } else {
    return "Group " + std::to_string(objectNames_.size()) + " objects";
  }
}

} // namespace editor
