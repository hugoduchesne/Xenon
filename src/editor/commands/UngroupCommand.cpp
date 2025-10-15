#include "UngroupCommand.h"

#include "ofLog.h"

namespace editor {

UngroupCommand::UngroupCommand(scene::GroupManager& groupManager,
                               scene::SceneManager& sceneManager,
                               scene::SelectionManager& selectionManager,
                               scene::GroupNode* group)
    : groupManager_(groupManager)
    , sceneManager_(sceneManager)
    , selectionManager_(selectionManager)
    , group_(group) {
  if (group_) {
    groupName_ = group_->getName();
  } else {
    ofLogWarning("UngroupCommand") << "Groupe null passé au constructeur";
  }
}

void UngroupCommand::execute() {
  if (!group_) {
    ofLogWarning("UngroupCommand") << "Impossible de dégrouper : groupe null";
    return;
  }

  // Sauvegarder les enfants avant le dégroupement
  // (GroupManager::ungroupObjects va sélectionner les objets extraits)
  extractedObjects_.clear();

  // Dégrouper via GroupManager
  bool success = groupManager_.ungroupObjects(group_);

  if (success) {
    // Récupérer les objets qui ont été sélectionnés par ungroupObjects
    auto selection = selectionManager_.getSelection();
    extractedObjects_.assign(selection.begin(), selection.end());
    ofLogVerbose("UngroupCommand") << "Groupe dissout : " << extractedObjects_.size() << " objets extraits";
    group_ = nullptr; // Le groupe n'existe plus
  } else {
    ofLogError("UngroupCommand") << "Échec du dégroupement";
  }
}

void UngroupCommand::undo() {
  if (extractedObjects_.empty()) {
    ofLogWarning("UngroupCommand") << "Impossible d'annuler : aucun objet à regrouper";
    return;
  }

  // Sélectionner les objets extraits
  selectionManager_.clearSelection();
  for (auto* obj : extractedObjects_) {
    selectionManager_.select(obj, true);
  }

  // Recréer le groupe via GroupManager
  group_ = groupManager_.groupSelectedObjects();

  if (group_) {
    // Restaurer le nom original du groupe
    // (GroupManager génère "Group_N", on veut le nom d'origine)
    // Note : GroupNode devrait avoir un setName(), sinon on garde le nouveau nom
    ofLogVerbose("UngroupCommand") << "Groupe recréé : " << group_->getName();
    extractedObjects_.clear();
  } else {
    ofLogError("UngroupCommand") << "Échec de la recréation du groupe";
  }
}

std::string UngroupCommand::getLabel() const {
  if (!groupName_.empty()) {
    return "Ungroup " + groupName_;
  } else if (group_) {
    return "Ungroup " + group_->getName();
  } else {
    return "Ungroup";
  }
}

} // namespace editor
