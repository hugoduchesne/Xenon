/**
 * @file ViewportManager.h
 * @brief Gestionnaire de layouts multi-vues pour rendu simultané
 * @date 2025-01-14
 */

#pragma once

#include "ofRectangle.h"

#include <array>
#include <vector>


// Forward declarations
namespace scene {
class Camera;
}

namespace render {

/**
 * @struct Viewport
 * @brief Représente une vue de rendu avec sa caméra associée
 */
struct Viewport {
  ofRectangle rect;       ///< Zone de rendu (x, y, largeur, hauteur) en pixels
  scene::Camera* camera;  ///< Pointeur vers caméra (non possédé)
  bool showGrid = true;   ///< Afficher grille 3D
  bool showGizmos = true; ///< Afficher gizmos d'édition
  bool isActive = false;  ///< Viewport actuellement sous la souris

  /**
   * @brief Teste si un point est dans le viewport
   * @param x Position X en pixels
   * @param y Position Y en pixels
   * @return true si le point est dans le viewport
   */
  bool contains(float x, float y) const;
};

/**
 * @class ViewportManager
 * @brief Gère les différents layouts de vues (Single, Quad, Split)
 * @details Permet d'afficher 1 à 4 vues simultanément avec caméras différentes
 */
class ViewportManager {
public:
  /**
   * @enum Layout
   * @brief Types de layouts disponibles
   */
  enum class Layout {
    Single,         ///< 1 vue plein écran
    Quad,           ///< 4 vues en grille 2×2
    VerticalSplit,  ///< 2 vues verticales (gauche/droite)
    HorizontalSplit ///< 2 vues horizontales (haut/bas)
  };

  ViewportManager() = default;

  /**
   * @brief Définit le layout avec les caméras fournies
   * @param layout Type de layout
   * @param windowWidth Largeur de la fenêtre en pixels
   * @param windowHeight Hauteur de la fenêtre en pixels
   * @param cameras Tableau de 4 caméras (Persp, Top, Front, Right)
   * @post Les viewports sont recalculés selon le layout
   */
  void
  setLayout(Layout layout, int windowWidth, int windowHeight, const std::array<scene::Camera*, 4>& cameras);

  /**
   * @brief Met à jour les dimensions lors d'un resize de fenêtre
   * @param windowWidth Nouvelle largeur
   * @param windowHeight Nouvelle hauteur
   */
  void resize(int windowWidth, int windowHeight);

  /**
   * @brief Récupère tous les viewports actifs
   * @return Référence constante vers le vecteur de viewports
   */
  const std::vector<Viewport>& getViewports() const {
    return viewports_;
  }

  /**
   * @brief Trouve le viewport sous une position souris
   * @param x Position X en pixels
   * @param y Position Y en pixels
   * @return Pointeur vers viewport trouvé (nullptr si aucun)
   */
  Viewport* getViewportAt(float x, float y);

  /**
   * @brief Récupère le layout actuel
   * @return Type de layout actif
   */
  Layout getLayout() const {
    return layout_;
  }

  /**
   * @brief Définit quel viewport est actif
   * @param index Index du viewport (-1 pour aucun)
   * @post Seul le viewport à cet index a isActive = true
   */
  void setActiveViewport(int index);

private:
  Layout layout_ = Layout::Quad;
  std::vector<Viewport> viewports_;
  int windowWidth_ = 1920;
  int windowHeight_ = 1080;
  std::array<scene::Camera*, 4> cameras_;

  /**
   * @brief Configure le layout Quad (4 vues 2×2)
   */
  void setupLayoutQuad();

  /**
   * @brief Configure le layout Single (1 vue plein écran)
   * @param cameraIndex Index de la caméra à utiliser (défaut: 0 = Perspective)
   */
  void setupLayoutSingle(int cameraIndex = 0);

  /**
   * @brief Configure le layout Vertical Split (2 vues gauche/droite)
   */
  void setupLayoutVerticalSplit();

  /**
   * @brief Configure le layout Horizontal Split (2 vues haut/bas)
   */
  void setupLayoutHorizontalSplit();
};

} // namespace render
