#include "TranslateTool.h"

#include "ToolHelpers.h"
#include "editor/History.h"
#include "editor/commands/TransformCommand.h"
#include "ofGraphics.h"
#include "scene/Object3D.h"

namespace tools {

TranslateTool::TranslateTool(scene::SelectionManager& selectionMgr)
    : Tool("Translate"), selectionMgr_(selectionMgr) {}

void TranslateTool::onMouseDown(glm::vec2 screenPos, glm::vec2 worldPos, const core::Modifiers& mods) {
  if (!selectionMgr_.hasSelection())
    return;

  // Tester si on clique sur un axe du gizmo
  glm::vec3 center = getSelectionCenter3D(selectionMgr_);
  activeAxis_ = gizmo_.hitTest(GizmoMode::Translate, screenPos, center, 50.0f, camera_);

  if (activeAxis_ != GizmoType::None) {
    isDragging_ = true;
    dragStart_ = worldPos;

    // Calculer la direction 2D projetée de l'axe sélectionné
    if (camera_) {
      glm::vec3 center2D = camera_->worldToScreen(center);
      glm::vec3 axisEnd3D;

      switch (activeAxis_) {
      case GizmoType::TranslateX:
        axisEnd3D = center + glm::vec3(50.0f, 0.0f, 0.0f);
        break;
      case GizmoType::TranslateY:
        axisEnd3D = center + glm::vec3(0.0f, 50.0f, 0.0f);
        break;
      case GizmoType::TranslateZ:
        axisEnd3D = center + glm::vec3(0.0f, 0.0f, 50.0f);
        break;
      default:
        axisEnd3D = center;
        break;
      }

      glm::vec3 axisEnd2D = camera_->worldToScreen(axisEnd3D);
      axisDirection2D_ = glm::normalize(glm::vec2(axisEnd2D.x - center2D.x, axisEnd2D.y - center2D.y));
    } else {
      // Fallback sans caméra
      axisDirection2D_ = glm::vec2(1.0f, 0.0f);
    }

    saveInitialPositions();

    // Désactiver la caméra pendant l'utilisation du gizmo
    // (Cette fonctionnalité sera gérée par Application)
  }
}

void TranslateTool::onMouseMove(glm::vec2 worldPos, const core::Modifiers& mods) {
  // Rien à faire
}

void TranslateTool::onMouseUp(glm::vec2 worldPos, const core::Modifiers& mods) {
  if (!isDragging_)
    return;

  isDragging_ = false;

  // Créer commande undo/redo si History disponible
  if (history_ && !initialPositions3D_.empty()) {
    // Calculer le delta total (position finale - position initiale)
    // On prend la première pour représenter le mouvement
    auto firstObj = selectionMgr_.getSelection().begin();
    if (firstObj != selectionMgr_.getSelection().end()) {
      auto* obj = *firstObj;
      auto it = initialPositions3D_.find(obj);
      if (it != initialPositions3D_.end()) {
        glm::vec3 delta = obj->getLocalPosition() - it->second;

        // Créer liste d'objets
        std::vector<scene::SceneObject*> objects;
        for (auto* o : selectionMgr_.getSelection()) {
          objects.push_back(o);
        }

        // Enregistrer la commande avec états initiaux explicites
        auto cmd = std::make_unique<editor::TransformCommand>(
            editor::TransformType::Move, objects, initialPositions3D_, delta);
        history_->record(std::move(cmd));
      }
    }
  }

  initialPositions2D_.clear();
  initialPositions3D_.clear();
}

void TranslateTool::onMouseDrag(glm::vec2 worldPos, glm::vec2 delta, const core::Modifiers& mods) {
  if (!isDragging_) {
    // Ceci ne devrait JAMAIS être appelé si isDragging_ est false
    return;
  }

  glm::vec2 totalDelta = worldPos - dragStart_;
  applyTranslation(totalDelta);
}

void TranslateTool::draw() {
  if (!selectionMgr_.hasSelection())
    return;

  // Dessiner la bounding box de la sélection
  selectionMgr_.drawBounds(ofColor::cyan);

  // Dessiner le gizmo au centre de la sélection (toujours visible)
  glm::vec3 center = getSelectionCenter3D(selectionMgr_);
  drawGizmoWithDepthTest([&]() { gizmo_.drawTranslate(center, 50.0f); });
}

void TranslateTool::saveInitialPositions() {
  initialPositions2D_.clear();
  initialPositions3D_.clear();

  for (auto* obj : selectionMgr_.getSelection()) {
    // Tous les SceneObject ont getLocalPosition() via SceneNode
    initialPositions3D_[obj] = obj->getLocalPosition();
  }
}

void TranslateTool::applyTranslation(glm::vec2 delta) {
  glm::vec3 translationDelta(0.0f);

  // Déterminer le delta selon l'axe sélectionné
  switch (activeAxis_) {
  case GizmoType::TranslateX:
    translationDelta = glm::vec3(delta.x, 0.0f, 0.0f);
    break;
  case GizmoType::TranslateY:
    translationDelta = glm::vec3(0.0f, delta.y, 0.0f);
    break;
  case GizmoType::TranslateZ:
    // Pour l'axe Z, projeter le delta 2D sur la direction de l'axe Z projeté
    {
      float projectedDistance = glm::dot(delta, axisDirection2D_);
      translationDelta = glm::vec3(0.0f, 0.0f, -projectedDistance); // Inversé pour correspondre à l'intuition
    }
    break;
  default:
    // Si aucun axe spécifique, mouvement libre en X et Y
    translationDelta = glm::vec3(delta.x, delta.y, 0.0f);
    break;
  }

  for (auto* obj : selectionMgr_.getSelection()) {
    // Tous les SceneObject ont setLocalPosition() via SceneNode
    auto it3D = initialPositions3D_.find(obj);
    if (it3D != initialPositions3D_.end()) {
      glm::vec3 newPos = it3D->second + translationDelta;
      obj->setLocalPosition(newPos);
    }
  }
}

} // namespace tools
