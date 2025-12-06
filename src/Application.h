/**
 * @file Application.h
 * @brief Classe principale de l'application Xenon (éditeur de scène 3D)
 */

#pragma once

#include "core/EventSystem.h"
#include "core/InputManager.h"
#include "core/events.h"
#include "editor/EditorActions.h"
#include "editor/History.h"
#include "ofMain.h"
#include "primitives/2d/Rectangle2D.h"
#include "render/Renderer.h"
#include "render/ResourceCache.h"
#include "render/SequenceExporter.h"
#include "render/VariantManager.h"
#include "sampling/GridSampler.h"
#include "scene/CameraManager.h"
#include "scene/GroupManager.h"
#include "scene/SceneFactory.h"
#include "scene/SceneManager.h"
#include "scene/SelectionManager.h"
#include "tools/ToolManager.h"
#include "ui/AssetPanel.h"
#include "ui/CompositeShapesPanel.h"
#include "ui/ExportPanel.h"
#include "ui/RenderPanel.h"
#include "ui/UIManager.h"

#include <memory>
#include <vector>

/**
 * @class Application
 * @brief Point d'entrée principal de l'application Xenon (REFACTORED)
 *
 * @details Orchestre tous les systèmes (core, scene, tools, ui).
 * Reçoit les événements OF et les dispatche via InputManager/EventSystem.
 *
 * Architecture simplifiée :
 * - Application : Orchestration minimale (setup/update/draw)
 * - EditorActions : Actions métier (delete, undo, group, focus, etc.)
 * - DemoScene : Setup de la scène de démo
 *
 * @note Hérite de ofBaseApp (callbacks OpenFrameworks)
 */
class Application : public ofBaseApp {
public:
  Application();

  void setup() override;
  void update() override;
  void draw() override;
  void exit() override;

  /**
   * @name OpenFrameworks Callbacks (Adaptateurs)
   * @brief Convertit les événements OpenFrameworks → InputManager/EventSystem
   * @{
   */
  void keyPressed(int key) override;
  void keyReleased(int key) override;
  void mouseMoved(int x, int y) override;
  void mouseDragged(int x, int y, int button) override;
  void mousePressed(int x, int y, int button) override;
  void mouseReleased(int x, int y, int button) override;
  void mouseScrolled(int x, int y, float scrollX, float scrollY) override;
  void mouseEntered(int x, int y) override;
  void mouseExited(int x, int y) override;
  void windowResized(int w, int h) override;
  void dragEvent(ofDragInfo dragInfo) override;
  void gotMessage(ofMessage msg) override;
  /** @} */

  rendering::VariantManager& getVariantManager() {
    return variantManager_;
  }

  render::ResourceCache& getResourceCache() {
    return resourceCache_;
  }

private:
  // === Core Systems ===
  core::EventSystem eventSystem_;
  core::InputManager inputManager_;
  
  // === Scene Systems ===
  scene::SceneManager sceneManager_;
  scene::SelectionManager selectionManager_;
  scene::SceneFactory sceneFactory_;
  scene::GroupManager groupManager_;
  
  // === Editor Systems ===
  editor::History history_;
  std::unique_ptr<EditorActions> editorActions_; // ✅ NEW: Centralized actions
  
  // === Tools & UI ===
  tools::ToolManager toolManager_;
  ui::UIManager uiManager_;

  // === Camera System ===
  scene::CameraManager cameraManager_;
  int activeViewportCameraIndex_ = 0;

  // === Resources ===
  rendering::VariantManager variantManager_;
  render::ResourceCache resourceCache_;

  // === UI Panels ===
  std::shared_ptr<ui::AssetPanel> assetPanel_;
  std::shared_ptr<ui::ExportPanel> exportPanel_;
  std::shared_ptr<ui::CompositeShapesPanel> compositeShapesPanel_;
  std::shared_ptr<ui::RenderPanel> renderPanel_;

  // === Rendering ===
  render::SequenceExporter sequenceExporter_;
  render::Renderer renderer_;

  // === State ===
  std::vector<core::EventBus::Connection> eventConnections_;
  bool isMouseDown_ = false;
  glm::vec2 lastMousePos_;
  ofColor backgroundColor_ = ofColor(50);
  void* handCursor_ = nullptr;
  bool isPanning_ = false;

  // === Setup Methods ===
  void setupTools();
  void setupEventHandlers();
  void setupUI();

  // === Event Handlers (simplified) ===
  void handlePointerInput(const core::PointerInput& input);
  void handleInputAction(const core::InputAction& action);

  // === Utilities ===
  glm::vec2 screenToWorld(const glm::vec2& screenPos);
  core::Modifiers readModifiers() const noexcept;
  bool isMouseOverUI(const glm::vec2& mousePos) const noexcept;
};
