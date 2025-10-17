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
  // Si group_ est null, essayer de retrouver le groupe dans la sélection
  if (!group_) {
    auto currentSelection = selectionManager_.getSelectedObjects();
    for (auto* obj : currentSelection) {
      if (auto* grp = dynamic_cast<scene::GroupNode*>(obj)) {
        if (grp->getName() == groupName_) {
          group_ = grp;
          break;
        }
      }
    }
  }

  if (!group_) {
    ofLogWarning("UngroupCommand") << "Impossible de dégrouper : groupe non trouvé";
    return;
  }

  // Sauvegarder les enfants avant le dégroupement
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

  // Vérifier que les objets extraits sont toujours valides
  // (ils peuvent avoir été supprimés entre temps)
  std::vector<scene::SceneObject*> validObjects;
  for (auto* obj : extractedObjects_) {
    // Note: On ne peut pas vraiment vérifier si le pointeur est valide
    // On fait confiance au fait qu'on n'a pas supprimé les objets
    validObjects.push_back(obj);
  }

  if (validObjects.empty()) {
    ofLogWarning("UngroupCommand") << "Aucun objet valide à regrouper";
    return;
  }

  // Sélectionner les objets extraits
  selectionManager_.clearSelection();
  for (auto* obj : validObjects) {
    selectionManager_.select(obj, true);
  }

  // Recréer le groupe via GroupManager
  group_ = groupManager_.groupSelectedObjects();

  if (group_) {
    ofLogVerbose("UngroupCommand") << "Groupe recréé : " << group_->getName();
    // NE PAS clear extractedObjects_ pour permettre un redo ultérieur
    // extractedObjects_.clear();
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
