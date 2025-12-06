/**
 * @file PropertiesPanel.h
 * @brief Panneau de propriétés pour éditer les attributs des objets sélectionnés
 */

#pragma once

#include "UIManager.h"
#include "scene/SceneObject.h"
#include "scene/SelectionManager.h"

#include <functional>

namespace scene {
class SceneManager;
}

namespace tools {
class ToolManager;
}

namespace editor {
class History;
}

namespace rendering {
class VariantManager;
}

namespace ui {

/**
 * @class PropertiesPanel
 * @brief Panneau UI d'édition des propriétés d'objets
 *
 * @details Affiche et permet d'éditer les propriétés (position, rotation,
 * scale, couleurs, matériaux) de l'objet sélectionné. Se met à jour
 * automatiquement quand la sélection change ou après une transformation.
 *
 * @note God Object candidat : sera scindé en sous-panels dans le Lot #2
 */
class PropertiesPanel : public UIPanel {
public:
  /**
   * @brief Construit le panneau de propriétés
   * @param x Position X du panneau
   * @param y Position Y du panneau
   * @param width Largeur du panneau
   * @param height Hauteur du panneau
   */
  PropertiesPanel(float x, float y, float width, float height);

  /**
   * @brief Initialise les contrôles ofxGui (sliders, toggles, etc.)
   * @note Appelé une fois au démarrage
   */
  void setup() override;

  /**
   * @brief Met à jour les valeurs affichées selon la sélection
   * @note Appelé chaque frame (god method - sera refactorisé au Lot #2)
   */
  void update() override;

  /**
   * @brief Dessine le panneau et les contrôles
   * @note Appelé chaque frame après update()
   */
  void draw() override;

  /**
   * @brief Définit le gestionnaire de sélection
   * @param selectionManager Pointeur vers le SelectionManager (non-null)
   */
  void setSelectionManager(scene::SelectionManager* selectionManager);

  /**
   * @brief Définit le gestionnaire d'outils
   * @param toolManager Pointeur vers le ToolManager (non-null)
   */
  void setToolManager(tools::ToolManager* toolManager);

  /**
   * @brief Définit l'historique d'undo/redo
   * @param history Pointeur vers History (non-null)
   */
  void setHistory(editor::History* history);

  /**
   * @brief Définit le gestionnaire de variants
   * @param variantManager Pointeur vers VariantManager (non-null)
   */
  void setVariantManager(rendering::VariantManager* variantManager);

  /**
   * @brief Définit le gestionnaire de scène
   * @param sceneManager Pointeur vers SceneManager (non-null)
   */
  void setSceneManager(scene::SceneManager* sceneManager);

  /**
   * @brief Met à jour les sliders selon le type d'objet sélectionné
   * @complexity O(1) - simple affectation de valeurs
   */
  void updateProperties();

  /**
   * @brief Reconstruit dynamiquement le panneau selon le type d'objet
   * @note Ajoute/retire des contrôles UI selon les propriétés disponibles
   */
  void rebuildPanel();

  // Callback pour notifier du changement de background
  void setBgColorCallback(std::function<void(const ofColor&)> callback) {
    bgColorCallback_ = callback;
  }

  // Accesseur pour le flag "Show Bounds"
  bool getShowBounds() const {
    return showBounds_;
  }

private:
  scene::SelectionManager* selectionManager_;
  scene::SceneManager* sceneManager_ = nullptr;
  tools::ToolManager* toolManager_;
  editor::History* history_ = nullptr;
  rendering::VariantManager* variantManager_ = nullptr;

  // Sous-fonctions de update() (refactor Lot #1)
  void handleBackgroundColorChange();
  void handleSelectionChange();
  void handleToolTransformationEnd();
  void handleColorSliderChanges();
  void handleTransform3DSliderChanges();
  void handlePendingSliderCommand(); // Nouveau : gère l'enregistrement de commande après drag slider

  // Paramètres de scène globaux
  ofxColorSlider bgColorSlider_;

  // Propriétés de position
  ofxFloatSlider posXSlider_;
  ofxFloatSlider posYSlider_;
  ofxFloatSlider posZSlider_;

  // Propriétés de rotation et échelle
  ofxFloatSlider rotationSlider_;
  ofxFloatSlider scaleXSlider_;
  ofxFloatSlider scaleYSlider_;

  // Propriétés de couleur (pour Object2D)
  ofxColorSlider fillColorSlider_;
  ofxColorSlider strokeColorSlider_;
  ofxFloatSlider strokeWidthSlider_;

  // Propriétés de taille (pour toutes les formes 2D)
  ofxFloatSlider widthSlider_;
  ofxFloatSlider heightSlider_;

  // Propriétés spécifiques au polygone
  ofxIntSlider numSidesSlider_;

  // Propriétés spécifiques à l'étoile
  ofxIntSlider numBranchesSlider_;
  ofxFloatSlider innerRadiusSlider_;

  // Propriétés 3D
  ofxFloatSlider rotationXSlider_;
  ofxFloatSlider rotationYSlider_;
  ofxFloatSlider rotationZSlider_;
  ofxFloatSlider scaleZSlider_;

  // Propriétés de matériau 3D
  ofxColorSlider colorSlider3D_;
  ofxColorSlider specularColorSlider_;
  ofxFloatSlider shininessSlider_;
  ofxFloatSlider reflectivitySlider_;  // ✅ NEW: Environment reflection intensity
  ofxToggle wireframeToggle_;
  ofxToggle showBoundsToggle_;

  // Variants visuels
  ofxLabel variantLabel_;
  std::vector<std::shared_ptr<ofxButton>> variantButtons_; // Boutons dynamiques pour chaque variant
  std::vector<int> variantIndices_;                        // Index correspondant à chaque bouton

  // Callbacks
  void onBgColorChanged(ofColor& value);
  void onPositionChanged(float& value);
  void onPositionZChanged(float& value);
  void onRotationChanged(float& value);
  void onScaleChanged(float& value);
  void onStrokeWidthChanged(float& value);
  void onSizeChanged(float& value);
  void onPolygonChanged(int& value);
  void onStarChanged(float& value);

  // Callbacks 3D
  void onPosition3DChanged(float& value);
  void onRotation3DChanged(float& value);
  void onScale3DChanged(float& value);
  void onMaterialChanged(float& value);
  void onWireframeChanged(bool& value);
  void onShowBoundsChanged(bool& value);

  // Callback variants
  void onVariantButtonPressed(int variantIndex);

  // Objet actuellement affiché
  scene::SceneObject* currentObject_;
  bool hasObject2D_;
  bool hasObject3D_;
  bool hasRectangle2D_;
  bool hasEllipse2D_;
  bool hasPolygon2D_;
  bool hasStar2D_;
  bool hasLine2D_;

  // Flag pour éviter les callbacks lors de la mise à jour
  bool isUpdatingFromObject_;

  // Flag pour détecter quand un outil vient de se terminer
  bool wasTransforming_;

  // Callback externe pour le background
  std::function<void(const ofColor&)> bgColorCallback_;

  // Flag pour afficher les bounds
  bool showBounds_;

  // === Undo/Redo pour sliders ===
  // État initial sauvegardé au début d'un drag de slider
  glm::vec3 sliderInitialPosition_;
  glm::vec3 sliderInitialRotation_;
  glm::vec3 sliderInitialScale_;

  // Flag pour détecter si un drag de slider est en cours
  bool isSliderDragging_ = false;
  bool wasMousePressed_ = false; // Pour détecter le relâchement

  // Type de transformation en cours
  enum class SliderTransformType { None, Move, Rotate, Scale };
  SliderTransformType pendingSliderTransform_ = SliderTransformType::None;
};

} // namespace ui
