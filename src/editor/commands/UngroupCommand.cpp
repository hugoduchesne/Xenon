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

  // ✅ CORRECTION : Sauvegarder les NOMS des enfants avant le dégroupement (pas les pointeurs)
  extractedObjectNames_.clear();

  // Dégrouper via GroupManager
  bool success = groupManager_.ungroupObjects(group_);

  if (success) {
    // Récupérer les NOMS des objets qui ont été sélectionnés par ungroupObjects
    auto selection = selectionManager_.getSelection();
    for (auto* obj : selection) {
      extractedObjectNames_.push_back(obj->getName());
    }
    ofLogVerbose("UngroupCommand") << "Groupe dissout : " << extractedObjectNames_.size()
                                   << " objets extraits";
    group_ = nullptr; // Le groupe n'existe plus
  } else {
    ofLogError("UngroupCommand") << "Échec du dégroupement";
  }
}

void UngroupCommand::undo() {
  if (extractedObjectNames_.empty()) {
    ofLogWarning("UngroupCommand") << "Impossible d'annuler : aucun objet à regrouper";
    return;
  }

  // ✅ CORRECTION : Retrouver les objets par leurs NOMS (pas pointeurs!)
  std::vector<scene::SceneObject*> validObjects;
  const auto& allObjects = sceneManager_.getObjects(); // Référence, pas copie!

  for (const auto& name : extractedObjectNames_) {
    // Chercher l'objet par son nom
    for (const auto& objPtr : allObjects) {
      if (objPtr->getName() == name) {
        validObjects.push_back(objPtr.get());
        break;
      }
    }
  }

  if (validObjects.empty()) {
    ofLogWarning("UngroupCommand") << "Aucun objet valide à regrouper (objets supprimés?)";
    return;
  }

  // Sélectionner les objets retrouvés
  selectionManager_.clearSelection();
  for (auto* obj : validObjects) {
    selectionManager_.select(obj, true);
  }

  // Recréer le groupe via GroupManager
  group_ = groupManager_.groupSelectedObjects();

  if (group_) {
    ofLogVerbose("UngroupCommand") << "Groupe recréé : " << group_->getName();
    // NE PAS clear extractedObjectNames_ pour permettre un redo ultérieur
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
