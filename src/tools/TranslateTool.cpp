#include "TranslateTool.h"

#include "ToolHelpers.h"
#include "editor/History.h"
#include "editor/commands/TransformCommand.h"
#include "ofAppRunner.h"
#include "ofGraphics.h"
#include "scene/Object3D.h"

namespace tools {

TranslateTool::TranslateTool(scene::SelectionManager& selectionMgr)
    : Tool("Translate"), selectionMgr_(selectionMgr) {}

void TranslateTool::onMouseDown(glm::vec2 screenPos, glm::vec2 worldPos, const core::Modifiers& mods) {
  ofLogNotice("TranslateTool") << "onMouseDown appelé - screenPos: (" << screenPos.x << ", " << screenPos.y
                               << ")";
  ofLogNotice("TranslateTool") << "Camera: " << (camera_ ? "OK" : "NULL");

  if (!selectionMgr_.hasSelection()) {
    ofLogNotice("TranslateTool") << "Pas de sélection, abandon";
    return;
  }

  // Tester si on clique sur un axe du gizmo
  glm::vec3 center = getSelectionCenter3D(selectionMgr_);
  ofLogNotice("TranslateTool") << "Centre sélection: (" << center.x << ", " << center.y << ", " << center.z
                               << ")";

  // ✅ Passer ofGetHeight() pour la conversion Y (TODO : utiliser viewport height en quad view)
  activeAxis_ = gizmo_.hitTest(GizmoMode::Translate, screenPos, center, 50.0f, camera_, ofGetHeight());
  ofLogNotice("TranslateTool") << "Hit test résultat: " << (int) activeAxis_;

  if (activeAxis_ != GizmoType::None) {
    isDragging_ = true;
    dragStartScreen_ = screenPos; // ✅ Stocker la position écran (pas monde)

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

      // ✅ IMPORTANT : worldToScreen() retourne Y en bottom-up (OpenGL)
      // Convertir en top-down (OF) pour être cohérent avec les coordonnées souris
      float h = ofGetHeight();
      center2D.y = h - center2D.y;
      axisEnd2D.y = h - axisEnd2D.y;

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
  if (history_ && sceneManager_ && !initialPositions3D_.empty()) {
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

        // ✅ Enregistrer la commande avec sceneManager_ pour éviter crash undo/redo
        auto cmd = std::make_unique<editor::TransformCommand>(
            editor::TransformType::Move, *sceneManager_, objects, initialPositions3D_, delta);
        history_->record(std::move(cmd));
      }
    }
  }

  initialPositions2D_.clear();
  initialPositions3D_.clear();
}

void TranslateTool::onMouseDrag(glm::vec2 screenPos,
                                glm::vec2 worldPos,
                                glm::vec2 delta,
                                const core::Modifiers& mods) {
  if (!isDragging_) {
    // Ceci ne devrait JAMAIS être appelé si isDragging_ est false
    return;
  }

  // ✅ CORRECTION : Utiliser le delta en coordonnées ÉCRAN pour les axes 3D
  glm::vec2 screenDelta = screenPos - dragStartScreen_;
  applyTranslation(screenDelta);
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

void TranslateTool::applyTranslation(glm::vec2 screenDelta) {
  glm::vec3 translationDelta(0.0f);

  // Déterminer le delta selon l'axe sélectionné
  switch (activeAxis_) {
  case GizmoType::TranslateX:
  case GizmoType::TranslateY:
  case GizmoType::TranslateZ:
    // Pour les axes 3D, projeter le delta écran sur la direction de l'axe projeté
    {
      // ✅ CORRECTION : Utiliser le delta ÉCRAN (en pixels)
      // Le produit scalaire donne la distance le long de l'axe projeté
      float projectedDistance = glm::dot(screenDelta, axisDirection2D_);

      // ✅ Calculer le facteur d'échelle basé sur la distance caméra-objet
      // Plus l'objet est loin, plus le mouvement doit être grand pour le même delta écran
      float scaleFactor = 1.0f;

      if (camera_ && !initialPositions3D_.empty()) {
        // Calculer le centre de la sélection
        glm::vec3 center = getSelectionCenter3D(selectionMgr_);

        // Calculer la distance entre la caméra et le centre
        glm::vec3 camPos = camera_->getPosition();
        float distanceToCamera = glm::length(center - camPos);

        // ✅ CORRECTION : Réduire l'intensité de la translation (divisé par 3)
        // Calibré pour que 300 pixels = distance unités monde
        scaleFactor = distanceToCamera / 300.0f;
      }

      projectedDistance *= scaleFactor;

      // Appliquer le mouvement sur le bon axe en monde
      switch (activeAxis_) {
      case GizmoType::TranslateX:
        translationDelta = glm::vec3(projectedDistance, 0.0f, 0.0f);
        break;
      case GizmoType::TranslateY:
        translationDelta = glm::vec3(0.0f, projectedDistance, 0.0f);
        break;
      case GizmoType::TranslateZ:
        translationDelta = glm::vec3(0.0f, 0.0f, projectedDistance);
        break;
      default:
        translationDelta = glm::vec3(0.0f);
        break;
      }
    }
    break;
  default:
    // Si aucun axe spécifique, mouvement libre en X et Y (coordonnées monde)
    translationDelta = glm::vec3(screenDelta.x, screenDelta.y, 0.0f);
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
