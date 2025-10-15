/**
 * @file Renderer.h
 * @brief Responsable du rendu complet de l'application (3D + UI + debug)
 * @date 2025-01-13
 */

#pragma once

#include "ViewportManager.h"
#include "ofCamera.h"
#include "ofColor.h"

#include <array>
#include <string>


// Forward declarations
namespace scene {
class SceneManager;
class SelectionManager;
class Camera;
} // namespace scene

namespace tools {
class ToolManager;
}

namespace ui {
class UIManager;
}

namespace render {

/**
 * @class Renderer
 * @brief Orchestre tous les appels de rendu de l'application
 *
 * @details Responsable de :
 * - Rendu 3D (grille, scène, sélection, gizmos)
 * - Rendu UI (panneaux ofxGui)
 * - Rendu debug (infos en bas d'écran)
 *
 * @note Prend ofCamera* en paramètre (DIP : Dependency Inversion Principle)
 */
class Renderer {
public:
  /**
   * @brief Constructeur par défaut
   */
  Renderer();

  /**
   * @brief Initialise le ViewportManager avec les caméras
   * @param cameras Tableau de 4 caméras (Persp, Top, Front, Right)
   * @param windowWidth Largeur de fenêtre
   * @param windowHeight Hauteur de fenêtre
   * @post ViewportManager configuré en mode Quad par défaut
   */
  void setup(const std::array<scene::Camera*, 4>& cameras, int windowWidth, int windowHeight);

  /**
   * @brief Rendu complet de l'application avec multi-viewports
   * @param scene Gestionnaire de scène à dessiner
   * @param selection Gestionnaire de sélection (pour bounds/highlights)
   * @param tools Gestionnaire d'outils (pour gizmos)
   * @param ui Gestionnaire UI (pour panneaux)
   * @param bgColor Couleur de fond
   * @post Tous les viewports actifs sont rendus
   */
  void render(scene::SceneManager& scene,
              scene::SelectionManager& selection,
              tools::ToolManager& tools,
              ui::UIManager& ui,
              const ofColor& bgColor);

  /**
   * @brief Gère le resize de fenêtre
   * @param width Nouvelle largeur
   * @param height Nouvelle hauteur
   */
  void resize(int width, int height);

  /**
   * @brief Change le layout des viewports
   * @param layout Type de layout (Single, Quad, etc.)
   */
  void setLayout(ViewportManager::Layout layout);

  /**
   * @brief Obtient le ViewportManager
   * @return Référence au gestionnaire de viewports
   */
  ViewportManager& getViewportManager() {
    return viewportManager_;
  }

  /**
   * @brief Dessine la grille 3D au sol (plan XY, Z=0)
   * @details Grille de 2000 unités, 40 divisions, avec axes colorés (R/G/B)
   */
  void drawGrid3D();

  /**
   * @brief Affiche les informations de debug en bas de l'écran
   * @param toolName Nom de l'outil actif
   * @param selectionCount Nombre d'objets sélectionnés
   * @param objectCount Nombre total d'objets
   * @param camPos Position de la caméra
   */
  void
  drawDebugInfo(const std::string& toolName, int selectionCount, int objectCount, const glm::vec3& camPos);

private:
  ViewportManager viewportManager_;
  std::array<scene::Camera*, 4> cameras_;
  int windowWidth_ = 1920;
  int windowHeight_ = 1080;

  /**
   * @brief Rend un viewport individuel
   * @param viewport Viewport à rendre
   * @param scene Gestionnaire de scène
   * @param selection Gestionnaire de sélection
   * @param tools Gestionnaire d'outils
   */
  void renderViewport(const Viewport& viewport,
                      scene::SceneManager& scene,
                      scene::SelectionManager& selection,
                      tools::ToolManager& tools);

  /**
   * @brief Configure OpenGL pour un viewport
   * @param viewport Viewport à configurer
   * @details Configure glViewport, glScissor et matrices projection/view
   */
  void setupViewportGL(const Viewport& viewport);

  /**
   * @brief Dessine la bordure d'un viewport actif
   * @param viewport Viewport dont dessiner la bordure
   */
  void drawViewportBorder(const Viewport& viewport);

  void renderScene3D(ofCamera* camera,
                     scene::SceneManager& scene,
                     scene::SelectionManager& selection,
                     tools::ToolManager& tools);
  void renderUI(ui::UIManager& ui);
};

} // namespace render
