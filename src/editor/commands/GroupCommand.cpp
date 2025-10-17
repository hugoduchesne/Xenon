#include "GroupCommand.h"

#include "ofLog.h"

namespace editor {

GroupCommand::GroupCommand(scene::GroupManager& groupManager,
                           scene::SelectionManager& selectionManager,
                           const std::vector<scene::SceneObject*>& objectsToGroup)
    : groupManager_(groupManager), selectionManager_(selectionManager) {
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

  // NOTE: On suppose que la sélection courante contient déjà les bons objets
  // (soit lors du premier execute, soit restaurée par UngroupCommand::undo)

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

  // Retrouver le groupe par son nom dans la sélection courante
  auto currentSelection = selectionManager_.getSelectedObjects();
  scene::GroupNode* groupToUngroup = nullptr;

  for (auto* obj : currentSelection) {
    if (auto* group = dynamic_cast<scene::GroupNode*>(obj)) {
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
