#include "CreateObjectCommand.h"

#include "ofLog.h"

namespace editor {

CreateObjectCommand::CreateObjectCommand(scene::SceneManager& sceneManager,
                                         std::unique_ptr<scene::SceneObject> object)
    : sceneManager_(sceneManager), object_(std::move(object)) {
  if (!object_) {
    ofLogError("CreateObjectCommand") << "Objet null passé au constructeur";
  }
}

void CreateObjectCommand::execute() {
  if (!object_) {
    ofLogError("CreateObjectCommand") << "Impossible d'exécuter : objet null";
    return;
  }

  // Transférer l'ownership au SceneManager
  objectPtr_ = sceneManager_.addObject(std::move(object_));

  if (objectPtr_) {
    ofLogVerbose("CreateObjectCommand") << "Objet créé : " << objectPtr_->getName();
  } else {
    ofLogError("CreateObjectCommand") << "Échec de l'ajout de l'objet à la scène";
  }
}

void CreateObjectCommand::undo() {
  if (!objectPtr_) {
    ofLogError("CreateObjectCommand") << "Impossible d'annuler : objet non trouvé";
    return;
  }

  // Récupérer l'ownership depuis le SceneManager
  object_ = sceneManager_.extractObject(objectPtr_);

  if (object_) {
    ofLogVerbose("CreateObjectCommand") << "Objet retiré de la scène : " << object_->getName();
    objectPtr_ = nullptr;
  } else {
    ofLogError("CreateObjectCommand") << "Échec de l'extraction de l'objet";
  }
}

std::string CreateObjectCommand::getLabel() const {
  if (objectPtr_) {
    return "Create " + objectPtr_->getName();
  } else if (object_) {
    return "Create " + object_->getName();
  } else {
    return "Create Object";
  }
}

} // namespace editor
