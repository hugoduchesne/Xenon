/**
 * @file MeshData.h
 * @brief Structure de données pour mesh 3D
 * @date 2025-01-17
 */

#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace render {

/**
 * @struct MeshData
 * @brief Structure contenant les données d'un mesh 3D
 *
 * @details Stocke toutes les informations d'un mesh triangulé :
 * - Vertices (positions)
 * - Normales (pour l'éclairage)
 * - UV (coordonnées de texture)
 * - Indices (connectivité des triangles)
 * - Métadonnées (nom, matériau, bounding box)
 *
 * Utilisation typique :
 * ```cpp
 * MeshData mesh;
 * ObjLoader::loadFromFile("model.obj", meshes);
 * mesh.computeBounds(); // Calculer AABB
 * ```
 *
 * @note Cette structure est intermédiaire entre le chargement
 * et la création d'un ofVboMesh pour le rendu
 */
struct MeshData {
  /**
   * @brief Positions des vertices (X, Y, Z)
   * @details Tableau de vec3, un par vertex
   */
  std::vector<glm::vec3> vertices;

  /**
   * @brief Normales des vertices (X, Y, Z)
   * @details Tableau de vec3 normalisés, un par vertex
   * @note Peut être vide si le modèle n'a pas de normales
   */
  std::vector<glm::vec3> normals;

  /**
   * @brief Coordonnées de texture (U, V)
   * @details Tableau de vec2 dans [0,1], un par vertex
   * @note Peut être vide si le modèle n'a pas d'UV
   */
  std::vector<glm::vec2> uvs;

  /**
   * @brief Indices des triangles
   * @details Triplets d'indices pointant dans vertices[]
   * @note Taille = 3 * nombre de triangles
   */
  std::vector<uint32_t> indices;

  /**
   * @brief Nom du mesh
   * @details Extrait du fichier .obj ou généré automatiquement
   */
  std::string name;

  /**
   * @brief Nom du matériau associé (optionnel)
   * @details Référence vers un matériau défini dans .mtl
   * @note Peut être vide si pas de matériau
   */
  std::string materialName;

  /**
   * @brief Bounding box min (X, Y, Z)
   * @details Coin inférieur de la boîte englobante
   */
  glm::vec3 min = glm::vec3(FLT_MAX);

  /**
   * @brief Bounding box max (X, Y, Z)
   * @details Coin supérieur de la boîte englobante
   */
  glm::vec3 max = glm::vec3(-FLT_MAX);

  /**
   * @brief Calcule la bounding box à partir des vertices
   * @post min et max sont mis à jour
   * @complexity O(n) avec n = nombre de vertices
   */
  void computeBounds() {
    min = glm::vec3(FLT_MAX);
    max = glm::vec3(-FLT_MAX);

    for (const auto& v : vertices) {
      min = glm::min(min, v);
      max = glm::max(max, v);
    }
  }

  /**
   * @brief Obtient le centre de la bounding box
   * @return Centre (min + max) / 2
   */
  glm::vec3 getCenter() const {
    return (min + max) * 0.5f;
  }

  /**
   * @brief Obtient la taille de la bounding box
   * @return Dimensions (max - min)
   */
  glm::vec3 getSize() const {
    return max - min;
  }

  /**
   * @brief Teste si le mesh a des normales
   * @return true si normals.size() == vertices.size()
   */
  bool hasNormals() const {
    return normals.size() == vertices.size();
  }

  /**
   * @brief Teste si le mesh a des coordonnées UV
   * @return true si uvs.size() == vertices.size()
   */
  bool hasUVs() const {
    return uvs.size() == vertices.size();
  }

  /**
   * @brief Vide toutes les données du mesh
   * @post Toutes les listes sont vides
   */
  void clear() {
    vertices.clear();
    normals.clear();
    uvs.clear();
    indices.clear();
    name.clear();
    materialName.clear();
    min = glm::vec3(FLT_MAX);
    max = glm::vec3(-FLT_MAX);
  }
};

} // namespace render
