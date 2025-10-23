#pragma once

#include "Gizmo.h"
#include "Tool.h"
#include "scene/SelectionManager.h"

#include <glm/glm.hpp>
#include <unordered_map>

namespace tools {

/**
 * @brief Outil de rotation
 *
 * Permet de faire pivoter les objets sélectionnés autour de leur centre
 */
class RotateTool : public Tool {
public:
  RotateTool(scene::SelectionManager& selectionMgr);

  // Implémentation de Tool
  void onMouseDown(glm::vec2 screenPos, glm::vec2 worldPos, const core::Modifiers& mods) override;
  void onMouseMove(glm::vec2 worldPos, const core::Modifiers& mods) override;
  void onMouseUp(glm::vec2 worldPos, const core::Modifiers& mods) override;
  void
  onMouseDrag(glm::vec2 screenPos, glm::vec2 worldPos, glm::vec2 delta, const core::Modifiers& mods) override;

  void draw() override;

  // Curseur de rotation (croix)
  CursorType getCursorType() const override {
    return CursorType::Crosshair; // Curseur de précision
  }

  // Vérifier si on est en train de rotater
  bool isRotating() const {
    return isRotating_;
  }

private:
  scene::SelectionManager& selectionMgr_;
  Gizmo gizmo_;

  bool isRotating_ = false;
  glm::vec2 rotationCenter_;  // Centre de rotation
  glm::vec2 dragStart_;       // Position de départ du drag
  float initialAngle_ = 0.0f; // Angle initial du drag
  GizmoType activeAxis_ = GizmoType::None;

  // Sauvegarder les rotations initiales
  std::unordered_map<scene::SceneObject*, glm::vec3> initialRotations_;

  void saveInitialRotations();
  void applyRotation(float deltaAngle);
  float calculateAngle(glm::vec2 point, glm::vec2 center) const;
};

} // namespace tools
