#include "DeleteObjectCommand.h"

#include "ofLog.h"

namespace editor {

DeleteObjectCommand::DeleteObjectCommand(scene::SceneManager& sceneManager,
                                         scene::SelectionManager& selectionManager,
                                         const std::vector<scene::SceneObject*>& objects)
    : sceneManager_(sceneManager), selectionManager_(selectionManager), objectPtrs_(objects) {
  if (objectPtrs_.empty()) {
    ofLogWarning("DeleteObjectCommand") << "Liste d'objets vide";
  }
}

void DeleteObjectCommand::execute() {
  if (objectPtrs_.empty()) {
    ofLogWarning("DeleteObjectCommand") << "Impossible d'exécuter : aucun objet à supprimer";
    return;
  }

  // Extraire ownership de tous les objets depuis le SceneManager
  deletedObjects_.clear();
  for (auto* obj : objectPtrs_) {
    auto extracted = sceneManager_.extractObject(obj);
    if (extracted) {
      ofLogVerbose("DeleteObjectCommand") << "Objet supprimé : " << extracted->getName();
      deletedObjects_.push_back(std::move(extracted));
    } else {
      ofLogWarning("DeleteObjectCommand") << "Objet non trouvé dans la scène";
    }
  }

  // Effacer la sélection (les objets n'existent plus dans la scène)
  selectionManager_.clearSelection();
}

void DeleteObjectCommand::undo() {
  if (deletedObjects_.empty()) {
    ofLogWarning("DeleteObjectCommand") << "Impossible d'annuler : aucun objet à restaurer";
    return;
  }

  // Restaurer tous les objets dans le SceneManager
  objectPtrs_.clear();
  for (auto& obj : deletedObjects_) {
    std::string name = obj->getName(); // Sauvegarder avant le move
    auto* ptr = sceneManager_.addObject(std::move(obj));
    if (ptr) {
      ofLogVerbose("DeleteObjectCommand") << "Objet restauré : " << name;
      objectPtrs_.push_back(ptr);
    } else {
      ofLogError("DeleteObjectCommand") << "Échec de la restauration de l'objet";
    }
  }
  deletedObjects_.clear();

  // Restaurer la sélection
  selectionManager_.clearSelection();
  for (auto* obj : objectPtrs_) {
    selectionManager_.select(obj, true); // true = add to selection
  }
}

std::string DeleteObjectCommand::getLabel() const {
  size_t count = !deletedObjects_.empty() ? deletedObjects_.size() : objectPtrs_.size();

  if (count == 0) {
    return "Delete Object";
  } else if (count == 1) {
    if (!deletedObjects_.empty()) {
      return "Delete " + deletedObjects_[0]->getName();
    } else if (!objectPtrs_.empty()) {
      return "Delete " + objectPtrs_[0]->getName();
    }
  }

  return "Delete " + std::to_string(count) + " objects";
}

} // namespace editor
