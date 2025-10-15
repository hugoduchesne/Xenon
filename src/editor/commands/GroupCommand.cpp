#include "GroupCommand.h"

#include "ofLog.h"

namespace editor {

GroupCommand::GroupCommand(scene::GroupManager& groupManager,
                           scene::SelectionManager& selectionManager,
                           const std::vector<scene::SceneObject*>& objectsToGroup)
    : groupManager_(groupManager), selectionManager_(selectionManager), objectsToGroup_(objectsToGroup) {
  if (objectsToGroup_.size() < 2) {
    ofLogWarning("GroupCommand") << "Moins de 2 objets à grouper";
  }
}

void GroupCommand::execute() {
  if (objectsToGroup_.size() < 2) {
    ofLogWarning("GroupCommand") << "Impossible de grouper moins de 2 objets";
    return;
  }

  // Sélectionner les objets à grouper
  selectionManager_.clearSelection();
  for (auto* obj : objectsToGroup_) {
    selectionManager_.select(obj, true); // true = add to selection
  }

  // Créer le groupe via GroupManager (qui fait toute la logique)
  createdGroup_ = groupManager_.groupSelectedObjects();

  if (createdGroup_) {
    ofLogVerbose("GroupCommand") << "Groupe créé : " << createdGroup_->getName();
  } else {
    ofLogError("GroupCommand") << "Échec de la création du groupe";
  }
}

void GroupCommand::undo() {
  if (!createdGroup_) {
    ofLogWarning("GroupCommand") << "Impossible d'annuler : groupe non trouvé";
    return;
  }

  // Dégrouper via GroupManager (qui restaure les objets)
  bool success = groupManager_.ungroupObjects(createdGroup_);

  if (success) {
    ofLogVerbose("GroupCommand") << "Groupe dissout";
    createdGroup_ = nullptr;
  } else {
    ofLogError("GroupCommand") << "Échec du dégroupement";
  }
}

std::string GroupCommand::getLabel() const {
  if (createdGroup_) {
    return "Group " + std::to_string(objectsToGroup_.size()) + " objects → " + createdGroup_->getName();
  } else {
    return "Group " + std::to_string(objectsToGroup_.size()) + " objects";
  }
}

} // namespace editor
