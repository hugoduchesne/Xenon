/**
 * @file ObjLoader.h
 * @brief Chargement de modèles 3D via ofxAssimpModelLoader
 * @date 2025-01-17
 */

#pragma once

#include "render/MeshData.h"

#include <string>
#include <vector>

namespace io {

/**
 * @struct LoadSettings
 * @brief Configuration de chargement pour modèles 3D
 *
 * @details Paramètres pour contrôler le comportement de l'importation :
 * - Triangulation forcée
 * - Génération de normales/tangentes
 * - Mise à l'échelle (unité = cm par défaut)
 * - Recentrage du pivot
 */
struct LoadSettings {
  /**
   * @brief Forcer la triangulation des polygones
   * @details Convertit tous les quads/ngons en triangles
   */
  bool triangulate = true;

  /**
   * @brief Générer les normales si absentes
   * @details Calcule les normales smooth par vertex
   */
  bool generateNormals = true;

  /**
   * @brief Générer les tangentes (pour normal mapping)
   * @details Nécessite des UV valides
   */
  bool generateTangents = false;

  /**
   * @brief Facteur d'échelle (unité = cm)
   * @details 1.0 = pas de scaling, 0.01 = mètres → cm
   * @note Xenon utilise 1 unité = 1 cm par défaut
   */
  float unitScale = 1.0f;

  /**
   * @brief Normaliser le modèle pour qu'il ait une taille standard
   * @details Si > 0, scale le modèle pour que sa plus grande dimension = normalizeToSize
   * @note 0 = pas de normalisation, 80 = normaliser à 80 unités (cohérent avec primitives)
   */
  float normalizeToSize = 0.0f;

  /**
   * @brief Recentrer le pivot sur le centre de la bounding box
   * @details Translate tous les vertices pour centrer le modèle à l'origine
   */
  bool recenterPivot = true;

  /**
   * @brief Inverser les normales
   * @details Utile pour certains modèles avec faces inversées
   */
  bool flipNormals = false;

  /**
   * @brief Inverser l'axe Z (conversion de coordonnées)
   * @details Convertit Z-up → Y-up ou vice versa
   */
  bool flipZ = false;
};

/**
 * @class ObjLoader
 * @brief Chargeur de modèles 3D via ofxAssimpModelLoader
 *
 * @details Responsabilités :
 * - Charger fichiers .obj (et autres formats supportés par Assimp)
 * - Extraire mesh data (vertices, normales, UV, indices)
 * - Appliquer transformations (scale, recentrage)
 * - Convertir vers render::MeshData
 *
 * Formats supportés (via Assimp) :
 * - .obj (Wavefront)
 * - .fbx (Autodesk)
 * - .dae (Collada)
 * - .blend (Blender)
 * - .3ds (3D Studio)
 * - .ply (Stanford)
 * - Et bien d'autres...
 *
 * Cas d'usage :
 * ```cpp
 * LoadSettings settings;
 * settings.unitScale = 0.01f; // Convertir mètres → cm
 * settings.recenterPivot = true;
 *
 * std::vector<MeshData> meshes = ObjLoader::loadFromFile("model.obj", settings);
 * for (auto& mesh : meshes) {
 *   mesh.computeBounds();
 *   // Créer ImportedMesh3D...
 * }
 * ```
 *
 * @note Thread-safety : NON (utiliser depuis main thread uniquement)
 * @note Assimp doit être initialisé (via ofxAssimpModelLoader)
 */
class ObjLoader {
public:
  /**
   * @brief Charge un modèle 3D depuis un fichier
   * @param path Chemin vers fichier (.obj, .fbx, .dae, etc.)
   * @param settings Configuration de chargement
   * @return Vecteur de MeshData (un par sous-mesh)
   *
   * @post Chaque MeshData contient vertices, normals, uvs, indices
   * @post Les bounding boxes ne sont PAS calculées (appeler computeBounds())
   *
   * @details Si le modèle contient plusieurs meshes (ex: Cube + Sphere),
   * chaque mesh est retourné séparément dans le vecteur.
   *
   * @note Retourne un vecteur vide si échec du chargement
   * @complexity O(n) avec n = nombre de vertices total
   */
  static std::vector<render::MeshData> loadFromFile(const std::string& path,
                                                    const LoadSettings& settings = LoadSettings());

private:
  /**
   * @brief Applique les transformations post-chargement
   * @param meshes Vecteur de meshes à transformer
   * @param settings Configuration (scale, recentrage, etc.)
   * @post Tous les meshes sont transformés en place
   */
  static void applyTransformations(std::vector<render::MeshData>& meshes, const LoadSettings& settings);

  /**
   * @brief Recentre un mesh sur son pivot
   * @param mesh Mesh à recentrer
   * @post Tous les vertices sont translatés pour centrer à (0,0,0)
   */
  static void recenterMesh(render::MeshData& mesh);

  /**
   * @brief Applique un facteur d'échelle uniforme
   * @param mesh Mesh à scaler
   * @param scale Facteur d'échelle
   * @post Tous les vertices sont multipliés par scale
   */
  static void scaleMesh(render::MeshData& mesh, float scale);
};

} // namespace io
