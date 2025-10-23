#include "SelectionManager.h"

#include "GroupNode.h"
#include "Object2D.h"
#include "Object3D.h"
#include "ofGraphics.h"

namespace scene {

void SelectionManager::select(SceneObject* object, bool addToSelection) {
  if (!object)
    return;

  if (!addToSelection) {
    // Désélectionner tous les objets existants
    for (auto* obj : selection_) {
      obj->setSelected(false);
    }
    selection_.clear();
  }

  selection_.insert(object);
  object->setSelected(true);
  notifySelectionChanged();
}

void SelectionManager::deselect(SceneObject* object) {
  if (!object)
    return;

  auto it = selection_.find(object);
  if (it != selection_.end()) {
    object->setSelected(false);
    selection_.erase(it);
    notifySelectionChanged();
  }
}

void SelectionManager::clearSelection() {
  for (auto* obj : selection_) {
    obj->setSelected(false);
  }
  selection_.clear();
  notifySelectionChanged();
}

void SelectionManager::selectAll(const std::vector<SceneObject*>& objects) {
  clearSelection();
  for (auto* obj : objects) {
    if (obj) {
      selection_.insert(obj);
      obj->setSelected(true);
    }
  }
  notifySelectionChanged();
}

bool SelectionManager::isSelected(const SceneObject* object) const {
  return selection_.find(const_cast<SceneObject*>(object)) != selection_.end();
}

SceneObject* SelectionManager::getFirst() const {
  return selection_.empty() ? nullptr : *selection_.begin();
}

scene::Bounds2D SelectionManager::getSelectionBounds() const {
  if (selection_.empty()) {
    return scene::Bounds2D();
  }

  scene::Bounds2D globalBounds;
  bool first = true;

  for (auto* obj : selection_) {
    if (auto* obj2D = dynamic_cast<Object2D*>(obj)) {
      scene::Bounds2D objBounds = obj2D->boundsWorld2D();
      if (first) {
        globalBounds = objBounds;
        first = false;
      } else {
        globalBounds.expandToInclude(objBounds.min());
        globalBounds.expandToInclude(objBounds.max());
      }
    }
  }

  return globalBounds;
}

void SelectionManager::draw() const {
  // Dessiner les indicateurs de sélection pour chaque objet
  for (auto* obj : selection_) {
    if (auto* obj2D = dynamic_cast<Object2D*>(obj)) {
      obj2D->drawBounds(ofColor::cyan);
    } else if (auto* obj3D = dynamic_cast<Object3D*>(obj)) {
      obj3D->drawBounds(ofColor::cyan);
    }
  }
}

void SelectionManager::draw3D(const ofCamera& camera) const {
  // Dessiner les indicateurs de sélection pour chaque objet avec projection 3D
  for (auto* obj : selection_) {
    // ✅ Gérer GroupNode en priorité (avant Object2D/Object3D)
    if (auto* groupNode = dynamic_cast<GroupNode*>(obj)) {
      groupNode->drawBounds(ofColor::cyan);
    } else if (auto* obj2D = dynamic_cast<Object2D*>(obj)) {
      obj2D->drawBounds3D(camera, ofColor::cyan);
    } else if (auto* obj3D = dynamic_cast<Object3D*>(obj)) {
      obj3D->drawBounds(ofColor::cyan);
    }
  }
}

void SelectionManager::drawBounds(const ofColor& color) const {
  if (selection_.empty())
    return;

  scene::Bounds2D bounds = getSelectionBounds();

  ofPushStyle();
  ofNoFill();
  ofSetColor(color);
  ofSetLineWidth(2.0f);
  ofDrawRectangle(bounds.x, bounds.y, bounds.width(), bounds.height());
  ofPopStyle();
}

std::vector<SceneObject*> SelectionManager::getSelectedObjects() const {
  return std::vector<SceneObject*>(selection_.begin(), selection_.end());
}

void SelectionManager::notifySelectionChanged() {
  // TODO: Émettre un événement SelectionChanged via EventSystem
}

} // namespace scene
