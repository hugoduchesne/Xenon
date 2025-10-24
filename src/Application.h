/**
 * @file Application.h
 * @brief Classe principale de l'application Xenon (éditeur de scène 3D)
 */

#pragma once

#include "core/EventSystem.h"
#include "core/InputManager.h"
#include "core/events.h"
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

#include <vector>

/**
 * @class Application
 * @brief Point d'entrée principal de l'application Xenon
 *
 * @details Orchestre tous les systèmes (core, scene, tools, ui).
 * Reçoit les événements OF et les dispatche via InputManager/EventSystem.
 *
 * Architecture : Application → {EventSystem, InputManager, SceneManager,
 * SelectionManager, ToolManager, UIManager} → EventBus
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
   * @note Ces méthodes sont intentionnellement simples (1-2 lignes)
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

  /**
   * @brief Obtient le gestionnaire de variants
   * @return Référence vers VariantManager
   */
  rendering::VariantManager& getVariantManager() {
    return variantManager_;
  }

  /**
   * @brief Obtient le cache de ressources
   * @return Référence vers ResourceCache
   */
  render::ResourceCache& getResourceCache() {
    return resourceCache_;
  }

private:
  // Systèmes principaux
  core::EventSystem eventSystem_;
  core::InputManager inputManager_;
  scene::SceneManager sceneManager_;
  scene::SelectionManager selectionManager_;
  scene::SceneFactory sceneFactory_;
  scene::GroupManager groupManager_;
  editor::History history_;
  tools::ToolManager toolManager_;
  ui::UIManager uiManager_;

  // Caméras 3D (remplace ofEasyCam)
  scene::CameraManager cameraManager_;
  int activeViewportCameraIndex_ = 0; // Index de la caméra du viewport actif

  // Variants visuels
  rendering::VariantManager variantManager_;

  // Ressources graphiques (textures, modèles 3D)
  render::ResourceCache resourceCache_;

  // UI - Panel Assets (possédé par Application, référencé par UIManager)
  std::shared_ptr<ui::AssetPanel> assetPanel_;
  std::shared_ptr<ui::ExportPanel> exportPanel_;
  std::shared_ptr<ui::CompositeShapesPanel> compositeShapesPanel_;
  std::shared_ptr<ui::RenderPanel> renderPanel_;

  // Export séquence
  render::SequenceExporter sequenceExporter_;

  // Rendu
  render::Renderer renderer_;

  // Connexions aux événements (doivent rester en vie)
  std::vector<core::EventBus::Connection> eventConnections_;

  // État pour le drag
  bool isMouseDown_ = false;
  glm::vec2 lastMousePos_;

  // Couleur de fond
  ofColor backgroundColor_ = ofColor(50);

  // Curseur pour le pan (cache)
  void* handCursor_ = nullptr; ///< Curseur GLFW "main" pour le pan
  bool isPanning_ = false;     ///< true si on est en train de panner

  // Configuration
  void setupTools();
  void setupEventHandlers();
  void setupUI();

  // Gestion des événements
  void handlePointerInput(const core::PointerInput& input);
  void handleInputAction(const core::InputAction& action);
  void handlePrimarySelectAction(const core::InputAction& action, const glm::vec2& worldPos);
  void handleDeleteAction();
  void handleToolSelectionAction(const core::InputAction& action);

  /**
   * @brief Focus la caméra active sur la sélection actuelle
   * @details Calcule la bounding box englobante de tous les objets sélectionnés
   *          et ajuste la caméra pour les cadrer avec un padding de 20%.
   * @post La caméra active cadre tous les objets sélectionnés
   * @note Ne fait rien si aucun objet sélectionné
   */
  void focusOnSelection();

  // Utilitaires
  /**
   * @brief Convertit une position écran en coordonnées monde (plan Z=0)
   * @param screenPos Position écran en pixels (OF coords)
   * @return Position monde projetée sur le plan Z=0
   * @complexity O(1) - ray casting + intersection plan
   */
  glm::vec2 screenToWorld(const glm::vec2& screenPos);

  /**
   * @brief Lit l'état actuel des touches modificatrices
   * @return Struct Modifiers avec flags Shift/Ctrl/Alt/Super
   */
  core::Modifiers readModifiers() const noexcept;

  /**
   * @brief Test si la souris est au-dessus d'un panneau UI
   * @param mousePos Position souris en coordonnées écran
   * @return true si la souris est sur un panneau ofxGui
   */
  bool isMouseOverUI(const glm::vec2& mousePos) const noexcept;

  /**
   * @brief Test si on manipule actuellement un gizmo de transformation
   * @param worldPos Position monde de la souris
   * @return true si un outil avec gizmo est actif et la sélection non vide
   */
  bool isUsingGizmo(const glm::vec2& worldPos) const noexcept;
};
