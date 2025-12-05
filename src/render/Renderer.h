/**
 * @file Renderer.h
 * @brief Responsable du rendu complet de l'application (3D + UI + debug)
 */

#pragma once

#include "ShaderManager.h"
#include "ViewportManager.h"
#include "ofCamera.h"
#include "ofColor.h"
#include "ofFbo.h"
#include "ofLight.h"
#include "ofMesh.h"
#include "ofShader.h"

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

// ========== CONTEXTE DE RENDU GLOBAL ==========
// Ces variables sont mises à jour par le Renderer pendant le rendu
// et utilisées par les primitives 3D pour gérer l'éclairage correctement

/// Indique si l'éclairage est actuellement actif
extern bool g_lightingActive;

/// Indique si on utilise les shaders custom (vs Legacy ofLight)
extern bool g_useCustomShaders;

/// Pointeur vers le ShaderManager actif (nullptr si non disponible)
extern ShaderManager* g_activeShaderManager;

/// Matrices de vue et projection de la caméra active
extern glm::mat4 g_activeViewMatrix;
extern glm::mat4 g_activeProjectionMatrix;
extern glm::vec3 g_activeCameraPosition;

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
   * @brief Rend la scène pour l'export (sans UI, sans debug).
   * @param scene Gestionnaire de scène
   * @param cameraIndex Index de la caméra à utiliser (0 = Perspective par défaut)
   * @param bgColor Couleur de fond
   * @details Utilisé par ImageExporter/SequenceExporter pour rendre uniquement la scène.
   */
  void renderSceneForExport(scene::SceneManager& scene, int cameraIndex, const ofColor& bgColor);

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
   * @brief Active ou désactive l'éclairage de la scène
   * @param enabled true pour activer, false pour désactiver
   */
  void setLightingEnabled(bool enabled) {
    lightingEnabled_ = enabled;
  }

  /**
   * @brief Vérifie si l'éclairage est activé
   * @return true si l'éclairage est activé
   */
  bool isLightingEnabled() const {
    return lightingEnabled_;
  }

  /**
   * @brief Obtient le gestionnaire de shaders
   * @return Référence au ShaderManager
   */
  ShaderManager& getShaderManager() {
    return shaderManager_;
  }

  /**
   * @brief Active ou désactive le tone mapping post-process
   * @param enabled true pour activer
   */
  void setToneMappingEnabled(bool enabled) {
    toneMappingEnabled_ = enabled;
  }

  /**
   * @brief Vérifie si le tone mapping est activé
   * @return true si activé
   */
  bool isToneMappingEnabled() const {
    return toneMappingEnabled_;
  }

  /**
   * @brief Définit l'exposition du tone mapping
   * @param exposure Valeur d'exposition (défaut: 1.0)
   */
  void setToneMappingExposure(float exposure) {
    toneMappingExposure_ = exposure;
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

  // Système d'éclairage
  bool lightingEnabled_ = true;

  // ========== LEGACY (ofLight - temporairement désactivé) ==========
  ofLight keyLight_;  // Lumière principale (key light)
  ofLight fillLight_; // Lumière de remplissage (fill light)
  ofLight rimLight_;  // Lumière de contour (rim/back light)

  // ========== NOUVEAU SYSTÈME (Shaders personnalisés) ==========
  ShaderManager shaderManager_;

  // ========== POST-PROCESSING ==========
  ofFbo sceneFbo_;                     // Framebuffer pour capturer le rendu
  ofShader toneMappingShader_;         // Shader de tone mapping (Reinhard)
  ofMesh fullscreenQuad_;              // Mesh fullscreen pour le post-process
  bool toneMappingEnabled_ = false;    // Toggle tone mapping
  float toneMappingExposure_ = 1.0f;   // Exposition du tone mapping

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

  /**
   * @brief Initialise le système d'éclairage (3-point lighting)
   * @details Configure key light, fill light et rim light
   */
  void setupLighting();

  void renderScene3D(ofCamera* camera,
                     scene::SceneManager& scene,
                     scene::SelectionManager& selection,
                     tools::ToolManager& tools);
  void renderUI(ui::UIManager& ui);
};

} // namespace render
