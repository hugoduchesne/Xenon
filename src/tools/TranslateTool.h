#pragma once

#include "Gizmo.h"
#include "Tool.h"
#include "scene/SelectionManager.h"

#include <glm/glm.hpp>
#include <unordered_map>

namespace tools {

/**
 * @brief Outil de translation
 *
 * Permet de déplacer les objets sélectionnés
 */
class TranslateTool : public Tool {
public:
  explicit TranslateTool(scene::SelectionManager& selectionMgr);

  // Implémentation de Tool
  void onMouseDown(glm::vec2 screenPos, glm::vec2 worldPos, const core::Modifiers& mods) override;
  void onMouseMove(glm::vec2 worldPos, const core::Modifiers& mods) override;
  void onMouseUp(glm::vec2 worldPos, const core::Modifiers& mods) override;
  void
  onMouseDrag(glm::vec2 screenPos, glm::vec2 worldPos, glm::vec2 delta, const core::Modifiers& mods) override;

  void draw() override;

  // Curseur de déplacement (4 flèches)
  CursorType getCursorType() const override {
    return CursorType::Move; // Curseur de déplacement
  }

  // Vérifier si on est en train de translater
  bool isTranslating() const {
    return isDragging_;
  }

private:
  scene::SelectionManager& selectionMgr_;
  Gizmo gizmo_;

  // État du drag
  bool isDragging_ = false;
  glm::vec2 dragStartScreen_; // Position écran de départ du drag
  GizmoType activeAxis_ = GizmoType::None;
  glm::vec2 axisDirection2D_; // Direction 2D projetée de l'axe actif (écran)

  // Positions initiales des objets (2D et 3D)
  std::unordered_map<scene::SceneObject*, glm::vec2> initialPositions2D_;
  std::unordered_map<scene::SceneObject*, glm::vec3> initialPositions3D_;

  void saveInitialPositions();
  void applyTranslation(glm::vec2 screenDelta);
};

} // namespace tools
