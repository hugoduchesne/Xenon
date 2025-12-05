/**
 * @file AssetPanel.h
 * @brief Panel pour gérer les assets (textures, modèles 3D)
 */

#pragma once

#include "UIManager.h"
#include "ofxGui.h"
#include "render/ResourceCache.h"
#include "render/Texture.h"

#include <functional>
#include <memory>
#include <vector>

namespace ui {

/**
 * @class AssetPanel
 * @brief Panel UI pour gérer les assets graphiques (textures, modèles 3D)
 *
 * @details Responsabilités :
 * - Afficher la liste des textures chargées
 * - Afficher la liste des modèles 3D chargés
 * - Bouton "Import Image" pour charger de nouvelles textures
 * - Bouton "Import 3D Model" pour charger de nouveaux modèles
 * - Sélection de texture/modèle (callbacks vers Application)
 *
 * Architecture :
 * - Utilise render::ResourceCache pour charger/lister les assets
 * - Callbacks pour notifier la sélection d'un asset
 * - ofxGui pour l'interface (boutons, labels)
 *
 * Cas d'usage :
 * ```cpp
 * AssetPanel assetPanel(10, 400, 250, 600);
 * assetPanel.setupWithCache(resourceCache);
 *
 * assetPanel.setTextureSelectCallback([](auto tex) { ... });
 * assetPanel.setModelSelectCallback([](auto meshes, const std::string& path) { ... });
 * ```
 *
 * @note Les ressources sont partagées via shared_ptr (pas de copie)
 */
class AssetPanel : public UIPanel {
public:
  /**
   * @brief Constructeur
   * @param x Position X du panel
   * @param y Position Y du panel
   * @param width Largeur du panel
   * @param height Hauteur du panel
   */
  AssetPanel(float x, float y, float width, float height);

  /**
   * @brief Initialise le panel avec référence au ResourceCache
   * @param cache Référence vers le cache de ressources
   * @post Le panel peut charger et lister des textures
   */
  void setupWithCache(render::ResourceCache& cache);

  /**
   * @brief Setup de base (appelé par UIManager)
   */
  void setup() override;

  /**
   * @brief Mise à jour du panel
   */
  void update() override;

  /**
   * @brief Rendu du panel
   */
  void draw() override;

  /**
   * @brief Définit le callback de sélection de texture
   * @param cb Callback appelé quand une texture est sélectionnée
   *
   * @details Le callback reçoit un shared_ptr vers la texture sélectionnée.
   * Utiliser ce callback pour appliquer la texture aux objets de la scène.
   */
  void setTextureSelectCallback(std::function<void(std::shared_ptr<render::Texture>)> cb);

  /**
   * @brief Définit le callback de sélection de modèle 3D
   * @param cb Callback appelé quand un modèle est sélectionné
   *
   * @details Le callback reçoit un shared_ptr vers le vecteur de meshes + le path.
   * Utiliser ce callback pour créer un ImportedMesh3D dans la scène.
   */
  void setModelSelectCallback(
      std::function<void(std::shared_ptr<std::vector<render::MeshData>>, const std::string&)> cb);

  /**
   * @brief Définit le callback de création de grille d'image.
   * @param cb Callback(texture, rows, cols, spacing)
   */
  void setImageGridCallback(std::function<void(std::shared_ptr<render::Texture>, int, int, float)> cb);

  /**
   * @brief Définit le callback appelé après l'import d'une texture
   * @param cb Callback(texture) appelé juste après le chargement
   * @details Permet de faire du post-processing (filtres, etc.)
   */
  void setTextureImportedCallback(std::function<void(std::shared_ptr<render::Texture>)> cb);

  /**
   * @brief Rafraîchit la liste des textures depuis le cache
   * @details Utilisé pour mettre à jour l'UI après ajout de textures procédurales
   */
  void refreshTextureList();

private:
  /**
   * @brief Référence vers le cache de ressources
   * @note Non possédé par ce panel (pointeur observateur)
   */
  render::ResourceCache* cache_ = nullptr;

  // === Boutons & Labels ===
  ofxLabel assetsLabel_;       ///< Label "Assets"
  ofxButton importImageBtn_;   ///< Bouton "Import Image"
  ofxButton importModelBtn_;   ///< Bouton "Import 3D Model"
  ofxLabel texturesListLabel_; ///< Label "Textures:" (liste)
  ofxLabel modelsListLabel_;   ///< Label "Models:" (liste)

  /**
   * @brief Liste des textures chargées
   * @details Mise à jour à chaque import ou lors de update()
   */
  std::vector<std::shared_ptr<render::Texture>> textures_;

  /**
   * @brief Liste des modèles chargés (path + meshes)
   */
  std::vector<std::pair<std::string, std::shared_ptr<std::vector<render::MeshData>>>> models_;

  /**
   * @brief Index de la texture sélectionnée (-1 si aucune)
   */
  int selectedTextureIndex_ = -1;

  /**
   * @brief Index du modèle sélectionné (-1 si aucun)
   */
  int selectedModelIndex_ = -1;

  /**
   * @brief Flags pour ignorer le premier appel des boutons (bug ofxButton)
   */
  bool ignoreFirstClickImage_ = true;
  bool ignoreFirstClickModel_ = true;
  bool ignoreFirstClickGrid_ = true;

  // --- Image Grid UI ---
  ofxLabel gridLabel_;
  ofParameter<int> gridRowsParam_;
  ofParameter<int> gridColsParam_;
  ofParameter<float> gridSpacingParam_;
  ofxButton createGridBtn_;

  /**
   * @brief Callback appelé lors de la sélection d'une texture
   */
  std::function<void(std::shared_ptr<render::Texture>)> textureSelectCallback_;

  /**
   * @brief Callback appelé lors de la sélection d'un modèle 3D
   */
  std::function<void(std::shared_ptr<std::vector<render::MeshData>>, const std::string&)>
      modelSelectCallback_;

  /**
   * @brief Callback appelé lors de la création d'une grille d'image
   */
  std::function<void(std::shared_ptr<render::Texture>, int, int, float)> imageGridCallback_;

  /**
   * @brief Callback appelé après l'import d'une texture (pour post-processing)
   */
  std::function<void(std::shared_ptr<render::Texture>)> textureImportedCallback_;

  // === Méthodes internes ===

  /**
   * @brief Callback du bouton "Import Image"
   * @details Ouvre un dialogue système pour sélectionner PNG/JPG
   */
  void onImportImageClicked();

  /**
   * @brief Callback du bouton "Import 3D Model"
   * @details Ouvre un dialogue système pour sélectionner .obj/.fbx/.dae
   */
  void onImportModelClicked();

  /**
   * @brief Dessine la liste des textures
   * @details Affiche chaque texture avec son nom (et miniature si implémenté)
   */
  void drawTextureList();

  /**
   * @brief Dessine la liste des modèles 3D
   * @details Affiche chaque modèle avec son nom
   */
  void drawModelList();

  /**
   * @brief Rafraîchit la liste des modèles depuis le cache
   */
  void refreshModelList();

  /**
   * @brief Callback du bouton "Create Image Grid"
   */
  void onCreateGridClicked();
};

} // namespace ui
