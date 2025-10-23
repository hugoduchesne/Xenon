#include "RotateTool.h"

#include "ToolHelpers.h"
#include "editor/History.h"
#include "editor/commands/TransformCommand.h"
#include "ofGraphics.h"
#include "scene/Object3D.h"

#include <cmath>

namespace tools {

RotateTool::RotateTool(scene::SelectionManager& selectionMgr) : Tool("Rotate"), selectionMgr_(selectionMgr) {}

void RotateTool::onMouseDown(glm::vec2 screenPos, glm::vec2 worldPos, const core::Modifiers& mods) {
  if (!selectionMgr_.hasSelection())
    return;

  // Calculer le centre 3D de la sélection
  glm::vec3 center = getSelectionCenter3D(selectionMgr_);
  activeAxis_ = gizmo_.hitTest(GizmoMode::Rotate, screenPos, center, 60.0f, camera_);

  if (activeAxis_ == GizmoType::RotateX || activeAxis_ == GizmoType::RotateY
      || activeAxis_ == GizmoType::RotateZ) {
    isRotating_ = true;
    dragStart_ = worldPos;
    rotationCenter_ = glm::vec2(center.x, center.y);
    initialAngle_ = calculateAngle(worldPos, rotationCenter_);
    saveInitialRotations();
  }
}

void RotateTool::onMouseMove(glm::vec2 worldPos, const core::Modifiers& mods) {
  // Rien à faire
}

void RotateTool::onMouseUp(glm::vec2 worldPos, const core::Modifiers& mods) {
  if (!isRotating_)
    return;

  isRotating_ = false;

  // Créer commande undo/redo si History disponible
  if (history_ && sceneManager_ && !initialRotations_.empty()) {
    // Calculer le delta total (rotation finale - rotation initiale)
    auto firstObj = selectionMgr_.getSelection().begin();
    if (firstObj != selectionMgr_.getSelection().end()) {
      auto* obj = *firstObj;
      auto it = initialRotations_.find(obj);
      if (it != initialRotations_.end()) {
        glm::vec3 delta = obj->getLocalRotation() - it->second;

        // Créer liste d'objets
        std::vector<scene::SceneObject*> objects;
        for (auto* o : selectionMgr_.getSelection()) {
          objects.push_back(o);
        }

        // Enregistrer la commande avec états initiaux explicites
        auto cmd = std::make_unique<editor::TransformCommand>(
            editor::TransformType::Rotate, *sceneManager_, objects, initialRotations_, delta);
        history_->record(std::move(cmd));
      }
    }
  }

  initialRotations_.clear();
}

void RotateTool::onMouseDrag(glm::vec2 screenPos,
                             glm::vec2 worldPos,
                             glm::vec2 delta,
                             const core::Modifiers& mods) {
  if (!isRotating_)
    return;

  float deltaAngle = 0.0f;

  switch (activeAxis_) {
  case GizmoType::RotateX:
    // Rotation X : utiliser le delta Y TOTAL depuis le début (haut/bas)
    deltaAngle = -(worldPos.y - dragStart_.y) * 0.001f; // Sensibilité très réduite
    break;

  case GizmoType::RotateY:
    // Rotation Y : utiliser le delta X TOTAL depuis le début (gauche/droite)
    deltaAngle = (worldPos.x - dragStart_.x) * 0.001f; // Sensibilité très réduite
    break;

  case GizmoType::RotateZ:
    // Rotation Z : utiliser l'angle autour du centre (méthode originale)
    {
      float currentAngle = calculateAngle(worldPos, rotationCenter_);
      deltaAngle = currentAngle - initialAngle_;
    }
    break;

  default:
    return;
  }

  applyRotation(deltaAngle);
}

void RotateTool::draw() {
  if (!selectionMgr_.hasSelection())
    return;

  // Dessiner la bounding box de la sélection en magenta
  selectionMgr_.drawBounds(ofColor::magenta);

  // Dessiner le gizmo de rotation au centre de la sélection (toujours visible)
  glm::vec3 center = getSelectionCenter3D(selectionMgr_);
  drawGizmoWithDepthTest([&]() { gizmo_.drawRotate(center, 60.0f); });

  // Si on est en train de rotate, dessiner le centre et une ligne vers la souris
  if (isRotating_) {
    ofPushStyle();

    // Dessiner le centre de rotation
    ofSetColor(ofColor::magenta);
    ofNoFill();
    ofDrawCircle(rotationCenter_.x, rotationCenter_.y, 5);

    ofPopStyle();
  }
}

void RotateTool::saveInitialRotations() {
  initialRotations_.clear();

  for (auto* obj : selectionMgr_.getSelection()) {
    // Sauvegarder la rotation complète (pas juste une composante)
    initialRotations_[obj] = obj->getLocalRotation();
  }
}

void RotateTool::applyRotation(float deltaAngle) {
  for (auto* obj : selectionMgr_.getSelection()) {
    auto it = initialRotations_.find(obj);
    if (it != initialRotations_.end()) {
      // it->second est maintenant glm::vec3 (rotation initiale complète)
      glm::vec3 initialRot = it->second;
      float deltaAngleDeg = glm::degrees(deltaAngle);

      switch (activeAxis_) {
      case GizmoType::RotateX:
        obj->setLocalRotation(glm::vec3(initialRot.x + deltaAngleDeg, initialRot.y, initialRot.z));
        break;
      case GizmoType::RotateY:
        obj->setLocalRotation(glm::vec3(initialRot.x, initialRot.y + deltaAngleDeg, initialRot.z));
        break;
      case GizmoType::RotateZ:
        obj->setLocalRotation(glm::vec3(initialRot.x, initialRot.y, initialRot.z + deltaAngleDeg));
        break;
      default:
        // Rotation autour de Z par défaut
        obj->setLocalRotation(glm::vec3(initialRot.x, initialRot.y, initialRot.z + deltaAngleDeg));
        break;
      }
    }
  }
}

float RotateTool::calculateAngle(glm::vec2 point, glm::vec2 center) const {
  glm::vec2 dir = point - center;
  return std::atan2(dir.y, dir.x);
}

} // namespace tools
