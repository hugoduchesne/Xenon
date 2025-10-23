/**
 * @file CompositeShapesPanel.h
 * @brief Panel UI pour créer des formes vectorielles composées.
 */

#pragma once

#include "UIManager.h"
#include "editor/History.h"
#include "ofxGui.h"
#include "scene/CompositeShapeFactory.h"
#include "scene/GroupManager.h"
#include "scene/SceneManager.h"
#include "scene/SelectionManager.h"

#include <memory>

namespace ui {

/**
 * @class CompositeShapesPanel
 * @brief Interface pour créer des formes vectorielles composées prédéfinies.
 * @details Affiche des boutons pour instancier des formes comme maison, arbre, bonhomme, etc.
 */
class CompositeShapesPanel : public UIPanel {
public:
  /**
   * @brief Constructeur.
   * @param sceneManager Gestionnaire de scène
   * @param selectionManager Gestionnaire de sélection
   * @param groupManager Gestionnaire de groupes
   * @param history Historique undo/redo
   */
  CompositeShapesPanel(scene::SceneManager& sceneManager,
                       scene::SelectionManager& selectionManager,
                       scene::GroupManager& groupManager,
                       editor::History& history);

  /**
   * @brief Configure le panel (appelé par UIManager).
   */
  void setup() override;

  /**
   * @brief Affiche le panel (appelé par UIManager).
   */
  void draw() override;

private:
  scene::SceneManager& sceneManager_;
  scene::SelectionManager& selectionManager_;
  scene::GroupManager& groupManager_;
  editor::History& history_;

  // --- Boutons de création ---
  ofxButton houseBtn_;
  ofxButton treeBtn_;
  ofxButton stickmanBtn_;
  ofxButton carBtn_;
  ofxButton flowerBtn_;

  // --- Options ---
  ofParameter<bool> autoGroupParam_; ///< Grouper automatiquement les primitives

  // --- Flags pour ignorer premier clic (bug ofxButton) ---
  bool ignoreFirstClickHouse_ = true;
  bool ignoreFirstClickTree_ = true;
  bool ignoreFirstClickStickman_ = true;
  bool ignoreFirstClickCar_ = true;
  bool ignoreFirstClickFlower_ = true;

  // --- Callbacks ---
  void onCreateHouse();
  void onCreateTree();
  void onCreateStickman();
  void onCreateCar();
  void onCreateFlower();

  /**
   * @brief Crée une forme composée et optionnellement la groupe.
   * @param name Nom de la forme (pour logs)
   * @param createFunc Fonction de création (retourne liste d'objets)
   */
  void createAndGroup(const std::string& name, std::function<std::vector<scene::SceneObject*>()> createFunc);
};

} // namespace ui
