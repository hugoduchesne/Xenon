/**
 * @file SceneGraphPanel.h
 * @brief Panneau affichant le graphe de scène hiérarchique
 * @date 2025-01-13
 * 
 * @warning ⚠️ STATUS: INACTIVE - Désactivé dans UIManager
 * @note Code fonctionnel et testé (Lot F - Type Registry/Polymorphisme)
 * @note Pour activer : Décommenter dans UIManager::setupDefaultPanels() ligne 176-178
 * @see UIManager.cpp ligne 176
 */

#pragma once

#include "UIManager.h"
#include "scene/SceneManager.h"
#include "scene/SelectionManager.h"

#include <functional>

namespace ui {

// ========== Constantes de SceneGraphPanel (Lot G) ==========

/// @brief Décalage Y pour le titre du panneau (pixels)
constexpr float kSceneGraphTitleOffsetY = 20.0f;

/// @brief Décalage Y pour le début de la liste d'objets (pixels)
constexpr float kSceneGraphListOffsetY = 40.0f;

/// @brief Hauteur d'un élément dans la liste (pixels)
constexpr float kSceneGraphItemHeight = 25.0f;

/// @brief Rayon de l'icône de type d'objet (pixels)
constexpr float kSceneGraphIconRadius = 4.0f;

/// @brief Décalage X de l'icône depuis le bord gauche (pixels)
constexpr float kSceneGraphIconOffsetX = 15.0f;

/// @brief Décalage Y de l'icône depuis le haut de l'élément (pixels)
constexpr float kSceneGraphIconOffsetY = 8.0f;

/// @brief Décalage X du texte depuis le bord gauche (pixels)
constexpr float kSceneGraphTextOffsetX = 30.0f;

/// @brief Décalage Y du texte depuis le haut de l'élément (pixels)
constexpr float kSceneGraphTextOffsetY = 12.0f;

/// @brief Padding horizontal pour les éléments (pixels)
constexpr float kSceneGraphItemPaddingX = 5.0f;

/// @brief Décalage vertical pour le fond de sélection (pixels)
constexpr float kSceneGraphSelectionOffsetY = -2.0f;

/// @brief Padding X pour le panneau entier (pixels)
constexpr float kSceneGraphPanelPaddingX = 10.0f;

/// @brief Padding Y pour les instructions en bas (pixels)
constexpr float kSceneGraphInstructionsOffsetY = 20.0f;

class SceneGraphPanel : public UIPanel {
public:
  SceneGraphPanel(float x, float y, float width, float height);

  void setup() override;
  void update() override;
  void draw() override;

  void setSceneManager(scene::SceneManager* sceneManager);
  void setSelectionManager(scene::SelectionManager* selectionManager);
  void setSelectionCallback(std::function<void(scene::SceneObject*)> callback);

  void refreshSceneGraph();

private:
  scene::SceneManager* sceneManager_;
  scene::SelectionManager* selectionManager_;
  std::function<void(scene::SceneObject*)> selectionCallback_;

  // Liste des objets dans le graphe
  std::vector<scene::SceneObject*> sceneObjects_;

  // État de l'interface
  int selectedIndex_;
  bool needsRefresh_;

  // Callbacks
  void onObjectSelected(int index);
  void onObjectDoubleClicked(int index);

  // Utilitaires
  bool isObjectSelected(scene::SceneObject* obj) const;
};

} // namespace ui
