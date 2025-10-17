/**
 * @file ImportedMesh3D.h
 * @brief Objet 3D importé depuis fichier externe
 * @date 2025-01-17
 */

#pragma once

#include "ofMesh.h"
#include "render/MeshData.h"
#include "scene/Object3D.h"

#include <memory>
#include <string>
#include <vector>

namespace scene {

/**
 * @class ImportedMesh3D
 * @brief Objet 3D chargé depuis fichier (.obj, .fbx, etc.)
 *
 * @details Responsabilités :
 * - Charger depuis fichier via io::ObjLoader
 * - Stocker plusieurs sous-meshes (modèle multi-mesh)
 * - Convertir render::MeshData → ofVboMesh pour rendu
 * - Calcul de bounding box englobante
 * - Rendu avec matériaux
 *
 * Architecture :
 * - `meshes_` : Données brutes (MeshData)
 * - `vboMeshes_` : Meshes optimisés GPU (ofVboMesh)
 * - Un modèle peut avoir N sous-meshes (ex: personnage = tête + corps + jambes)
 *
 * Cas d'usage :
 * ```cpp
 * auto importedMesh = std::make_unique<ImportedMesh3D>("Character");
 * if (importedMesh->loadFromFile("models/character.obj")) {
 *   sceneManager.addObject(std::move(importedMesh));
 * }
 * ```
 *
 * @note Les meshes sont rendus avec ofVboMesh (GPU accelerated)
 * @note Support multi-mesh (un fichier → plusieurs meshes)
 */
class ImportedMesh3D : public Object3D {
public:
  /**
   * @brief Constructeur
   * @param name Nom de l'objet dans la scène
   */
  explicit ImportedMesh3D(const std::string& name = "ImportedMesh");

  /**
   * @brief Charge un modèle 3D depuis un fichier
   * @param path Chemin vers fichier (.obj, .fbx, .dae, etc.)
   * @return true si chargement réussi, false sinon
   *
   * @post Si succès : meshes_ et vboMeshes_ remplis, bounds calculée
   * @post Si échec : objet vide, rien à rendre
   *
   * @details Utilise io::ObjLoader pour charger et io::LoadSettings par défaut :
   * - Triangulation ON
   * - Génération normales ON
   * - Unité = cm (scale 1.0)
   * - Recentrage ON
   *
   * @complexity O(n) avec n = nombre total de vertices
   */
  bool loadFromFile(const std::string& path);

  /**
   * @brief Charge depuis MeshData déjà parsés
   * @param meshes Vecteur de MeshData à utiliser
   * @post meshes_ copié, vboMeshes_ généré, bounds calculée
   *
   * @details Utile si le chargement est fait manuellement
   * ou si les meshes viennent d'un cache
   */
  void loadFromMeshData(const std::vector<render::MeshData>& meshes);

  /**
   * @brief Rendu de l'objet
   * @details Dessine tous les sous-meshes avec leurs matériaux
   */
  void draw() const override;

  /**
   * @brief Mise à jour (vide pour un mesh statique)
   */
  void update(float deltaTime) override;

  /**
   * @brief Calcule la bounding box locale
   * @return Bounds3D englobant tous les sous-meshes
   */
  scene::Bounds3D boundsLocal() const override;

  /**
   * @brief Obtient le nombre de sous-meshes
   * @return Nombre de meshes dans le modèle
   */
  size_t getMeshCount() const {
    return meshes_.size();
  }

  /**
   * @brief Obtient un sous-mesh par index
   * @param index Index du mesh (0-based)
   * @return Référence const vers MeshData
   * @pre index < getMeshCount()
   */
  const render::MeshData& getMesh(size_t index) const {
    return meshes_[index];
  }

  /**
   * @brief Teste si le modèle est chargé
   * @return true si au moins un mesh présent
   */
  bool isLoaded() const {
    return !meshes_.empty();
  }

private:
  /**
   * @brief Données brutes des meshes
   * @details Un fichier peut contenir plusieurs meshes
   */
  std::vector<render::MeshData> meshes_;

  /**
   * @brief Meshes GPU-optimisés pour le rendu
   * @details Un ofMesh par MeshData, dans le même ordre
   */
  std::vector<ofMesh> vboMeshes_;

  /**
   * @brief Reconstruit les VBO meshes depuis meshes_
   * @post vboMeshes_.size() == meshes_.size()
   * @details Appelé après loadFromFile() ou loadFromMeshData()
   */
  void rebuildVBOs();

  /**
   * @brief Convertit un MeshData en ofMesh
   * @param meshData Mesh source
   * @return ofMesh prêt pour le rendu
   */
  ofMesh convertToVboMesh(const render::MeshData& meshData) const;
};

} // namespace scene
