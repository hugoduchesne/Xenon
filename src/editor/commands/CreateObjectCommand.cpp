#include "CreateObjectCommand.h"

#include "ofLog.h"

namespace editor {

CreateObjectCommand::CreateObjectCommand(scene::SceneManager& sceneManager,
                                         std::unique_ptr<scene::SceneObject> object)
    : sceneManager_(sceneManager), object_(std::move(object)) {
  if (!object_) {
    ofLogError("CreateObjectCommand") << "Null object passed to constructor";
  }
}

void CreateObjectCommand::execute() {
  if (!object_) {
    ofLogError("CreateObjectCommand") << "Cannot execute: null object";
    return;
  }

  // Transfer ownership to SceneManager
  objectPtr_ = sceneManager_.addObject(std::move(object_));

  if (objectPtr_) {
    ofLogVerbose("CreateObjectCommand") << "Object created: " << objectPtr_->getName();
  } else {
    ofLogError("CreateObjectCommand") << "Failed to add object to scene";
  }
}

void CreateObjectCommand::undo() {
  if (!objectPtr_) {
    ofLogError("CreateObjectCommand") << "Cannot undo: object not found";
    return;
  }

  // Retrieve ownership from SceneManager
  object_ = sceneManager_.extractObject(objectPtr_);

  if (object_) {
    ofLogVerbose("CreateObjectCommand") << "Object removed from scene: " << object_->getName();
    objectPtr_ = nullptr;
  } else {
    ofLogError("CreateObjectCommand") << "Failed to extract object";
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
