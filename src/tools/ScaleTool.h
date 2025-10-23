#pragma once

#include "Gizmo.h"
#include "Tool.h"
#include "scene/SelectionManager.h"

#include <glm/glm.hpp>
#include <unordered_map>

namespace tools {

/**
 * @brief Outil de mise à l'échelle
 *
 * Permet de redimensionner les objets sélectionnés
 */
class ScaleTool : public Tool {
public:
  ScaleTool(scene::SelectionManager& selectionMgr);

  // Implémentation de Tool
  void onMouseDown(glm::vec2 screenPos, glm::vec2 worldPos, const core::Modifiers& mods) override;
  void onMouseMove(glm::vec2 worldPos, const core::Modifiers& mods) override;
  void onMouseUp(glm::vec2 worldPos, const core::Modifiers& mods) override;
  void
  onMouseDrag(glm::vec2 screenPos, glm::vec2 worldPos, glm::vec2 delta, const core::Modifiers& mods) override;

  void draw() override;

  // Curseur de redimensionnement (flèche diagonale)
  CursorType getCursorType() const override {
    return CursorType::ResizeDiagonal; // Curseur de redimensionnement
  }

  // Vérifier si on est en train de scaler
  bool isScaling() const {
    return isScaling_;
  }

private:
  scene::SelectionManager& selectionMgr_;
  Gizmo gizmo_;

  bool isScaling_ = false;
  glm::vec2 scaleCenter_;        // Centre de mise à l'échelle
  glm::vec2 dragStartScreen_;    // Position écran de départ du drag
  float initialDistance_ = 1.0f; // Distance initiale du drag
  GizmoType activeAxis_ = GizmoType::None;
  glm::vec2 axisDirection2D_; // Direction 2D projetée de l'axe actif

  // Sauvegarder les échelles initiales (2D et 3D séparément)
  std::unordered_map<scene::SceneObject*, glm::vec2> initialScales2D_;
  std::unordered_map<scene::SceneObject*, glm::vec3> initialScales3D_;

  void saveInitialScales();
  void applyScale(float scaleFactor, bool uniform);
};

} // namespace tools
