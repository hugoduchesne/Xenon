#pragma once

#include "Tool.h"
#include "primitives/utils/Bounds2D.h"
#include "scene/SceneManager.h"
#include "scene/SelectionManager.h"

#include <glm/glm.hpp>

// Forward declaration
namespace render {
class ViewportManager;
}

namespace tools {

/**
 * @brief Outil de sélection
 *
 * Permet de sélectionner des objets :
 * - Clic simple : sélection d'un objet
 * - Shift + clic : ajout à la sélection
 * - Drag : rectangle de sélection
 */
class SelectTool : public Tool {
public:
  SelectTool(scene::SelectionManager& selectionMgr, scene::SceneManager& sceneMgr);

  // Implémentation de Tool
  void onMouseDown(glm::vec2 screenPos, glm::vec2 worldPos, const core::Modifiers& mods) override;
  void onMouseMove(glm::vec2 worldPos, const core::Modifiers& mods) override;
  void onMouseUp(glm::vec2 worldPos, const core::Modifiers& mods) override;
  void
  onMouseDrag(glm::vec2 screenPos, glm::vec2 worldPos, glm::vec2 delta, const core::Modifiers& mods) override;

  // Méthode pour le picking 3D
  void onMouseDown3D(glm::vec2 screenPos, const core::Modifiers& mods);

  void draw() override;

  // Curseur pour la sélection
  CursorType getCursorType() const override {
    return CursorType::Arrow; // Curseur par défaut
  }

  /**
   * @brief Définit le ViewportManager pour picking multi-view
   * @param viewportManager Pointeur vers le gestionnaire de viewports
   */
  void setViewportManager(render::ViewportManager* viewportManager) {
    viewportManager_ = viewportManager;
  }

private:
  scene::SelectionManager& selectionMgr_;
  scene::SceneManager& sceneMgr_;
  render::ViewportManager* viewportManager_ = nullptr;

  // État (minimal, pour compatibilité future si sélection rectangulaire réactivée)
  bool isDragging_ = false;
};

} // namespace tools
