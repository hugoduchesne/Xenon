#include "ScaleTool.h"

#include "ToolHelpers.h"
#include "editor/History.h"
#include "editor/commands/TransformCommand.h"
#include "ofAppRunner.h"
#include "ofGraphics.h"
#include "scene/Object3D.h"

#include <cmath>

namespace tools {

ScaleTool::ScaleTool(scene::SelectionManager& selectionMgr) : Tool("Scale"), selectionMgr_(selectionMgr) {}

void ScaleTool::onMouseDown(glm::vec2 screenPos, glm::vec2 worldPos, const core::Modifiers& mods) {
  if (!selectionMgr_.hasSelection())
    return;

  // Calculer le centre 3D de la sélection
  glm::vec3 center = getSelectionCenter3D(selectionMgr_);
  activeAxis_ = gizmo_.hitTest(GizmoMode::Scale, screenPos, center, 50.0f, camera_);

  if (activeAxis_ == GizmoType::ScaleX || activeAxis_ == GizmoType::ScaleY
      || activeAxis_ == GizmoType::ScaleZ) {
    isScaling_ = true;
    dragStartScreen_ = screenPos; // Stocker la position écran
    scaleCenter_ = glm::vec2(center.x, center.y);
    initialDistance_ = glm::length(worldPos - scaleCenter_);
    if (initialDistance_ < 1.0f)
      initialDistance_ = 1.0f;

    // ✅ Calculer la direction 2D projetée de l'axe sélectionné (comme TranslateTool)
    if (camera_) {
      glm::vec3 center2D = camera_->worldToScreen(center);
      glm::vec3 axisEnd3D;

      switch (activeAxis_) {
      case GizmoType::ScaleX:
        axisEnd3D = center + glm::vec3(50.0f, 0.0f, 0.0f);
        break;
      case GizmoType::ScaleY:
        axisEnd3D = center + glm::vec3(0.0f, 50.0f, 0.0f);
        break;
      case GizmoType::ScaleZ:
        axisEnd3D = center + glm::vec3(0.0f, 0.0f, 50.0f);
        break;
      default:
        axisEnd3D = center;
        break;
      }

      glm::vec3 axisEnd2D = camera_->worldToScreen(axisEnd3D);

      // Convertir en top-down (OF coords)
      float h = ofGetHeight();
      center2D.y = h - center2D.y;
      axisEnd2D.y = h - axisEnd2D.y;

      axisDirection2D_ = glm::normalize(glm::vec2(axisEnd2D.x - center2D.x, axisEnd2D.y - center2D.y));
    } else {
      axisDirection2D_ = glm::vec2(1.0f, 0.0f);
    }

    saveInitialScales();
  }
}

void ScaleTool::onMouseMove(glm::vec2 worldPos, const core::Modifiers& mods) {
  // Rien à faire
}

void ScaleTool::onMouseUp(glm::vec2 worldPos, const core::Modifiers& mods) {
  if (!isScaling_)
    return;

  isScaling_ = false;

  // Créer commande undo/redo si History disponible
  if (history_ && sceneManager_ && !initialScales3D_.empty()) {
    // Calculer le facteur de scale (scale finale / scale initiale)
    auto firstObj = selectionMgr_.getSelection().begin();
    if (firstObj != selectionMgr_.getSelection().end()) {
      auto* obj = *firstObj;
      auto it = initialScales3D_.find(obj);
      if (it != initialScales3D_.end()) {
        // Delta = scale finale / scale initiale (facteur multiplicatif)
        glm::vec3 delta = obj->getLocalScale() / it->second;

        // Créer liste d'objets
        std::vector<scene::SceneObject*> objects;
        for (auto* o : selectionMgr_.getSelection()) {
          objects.push_back(o);
        }

        // ✅ Enregistrer la commande avec sceneManager_ pour éviter crash undo/redo
        auto cmd = std::make_unique<editor::TransformCommand>(
            editor::TransformType::Scale, *sceneManager_, objects, initialScales3D_, delta);
        history_->record(std::move(cmd));
      }
    }
  }

  initialScales2D_.clear();
  initialScales3D_.clear();
}

void ScaleTool::onMouseDrag(glm::vec2 screenPos,
                            glm::vec2 worldPos,
                            glm::vec2 delta,
                            const core::Modifiers& mods) {
  if (!isScaling_)
    return;

  // ✅ CORRECTION : Projeter le delta écran sur l'axe sélectionné (pas distance 2D)
  glm::vec2 screenDelta = screenPos - dragStartScreen_;

  // Projeter sur la direction de l'axe
  float projectedDelta = glm::dot(screenDelta, axisDirection2D_);

  // Convertir en facteur de scale (sensibilité ajustée)
  float scaleFactor = 1.0f + (projectedDelta / 200.0f); // 200 pixels = 2x scale

  // Limiter le facteur de mise à l'échelle
  scaleFactor = std::max(0.1f, std::min(scaleFactor, 10.0f));

  // Appliquer la mise à l'échelle uniquement sur l'axe sélectionné
  applyScale(scaleFactor, false); // false = non-uniforme (1 axe)
}

void ScaleTool::draw() {
  if (!selectionMgr_.hasSelection())
    return;

  // Dessiner la bounding box de la sélection en orange
  selectionMgr_.drawBounds(ofColor::orange);

  // Dessiner le gizmo de scale au centre de la sélection (toujours visible)
  glm::vec3 center = getSelectionCenter3D(selectionMgr_);
  drawGizmoWithDepthTest([&]() { gizmo_.drawScale(center, 50.0f); });

  // Si on est en train de scale, dessiner le centre
  if (isScaling_) {
    ofPushStyle();

    // Dessiner le centre de mise à l'échelle
    ofSetColor(ofColor::orange);
    ofNoFill();
    ofDrawCircle(scaleCenter_.x, scaleCenter_.y, 5);

    ofPopStyle();
  }
}

void ScaleTool::saveInitialScales() {
  initialScales2D_.clear();
  initialScales3D_.clear();

  for (auto* obj : selectionMgr_.getSelection()) {
    // Tous les SceneObject ont getLocalScale() via SceneNode
    initialScales3D_[obj] = obj->getLocalScale();
  }
}

void ScaleTool::applyScale(float scaleFactor, bool uniform) {
  for (auto* obj : selectionMgr_.getSelection()) {
    // Tous les SceneObject ont setLocalScale() via SceneNode
    auto it3D = initialScales3D_.find(obj);
    if (it3D != initialScales3D_.end()) {
      glm::vec3 newScale = it3D->second;

      // Appliquer le scale selon l'axe sélectionné
      switch (activeAxis_) {
      case GizmoType::ScaleX:
        newScale.x *= scaleFactor;
        break;
      case GizmoType::ScaleY:
        newScale.y *= scaleFactor;
        break;
      case GizmoType::ScaleZ:
        newScale.z *= scaleFactor;
        break;
      default:
        // Scale uniforme si aucun axe spécifique
        newScale *= scaleFactor;
        break;
      }

      obj->setLocalScale(newScale);
    }
  }
}

} // namespace tools
