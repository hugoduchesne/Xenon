/**
 * @file Texture.h
 * @brief Wrapper OpenFrameworks texture avec métadonnées
 */

#pragma once

#include "ofImage.h"
#include "ofLog.h"
#include "ofTexture.h"

#include <glm/glm.hpp>
#include <string>

namespace render {

/**
 * @class Texture
 * @brief Wrapper autour de ofTexture avec métadonnées et gestion simplifiée
 *
 * @details Cette classe encapsule une texture OpenGL via ofTexture et ajoute :
 * - Chemin du fichier source (pour cache et debugging)
 * - Nom lisible (pour UI)
 * - Taille en pixels (pour UV mapping et UI)
 * - Méthodes bind/unbind simplifiées
 *
 * Cas d'usage :
 * - Charger des images PNG/JPG comme textures
 * - Appliquer des textures sur des objets 2D/3D
 * - Afficher des miniatures dans l'UI
 *
 * @note La texture utilise ofTexture en interne, donc compatible avec
 * tout le pipeline de rendu OpenFrameworks.
 */
class Texture {
public:
  /**
   * @brief Constructeur par défaut
   * @post La texture est invalide jusqu'à loadFromFile()
   */
  Texture() = default;

  /**
   * @brief Charge une texture depuis un fichier image
   * @param path Chemin vers fichier PNG/JPG/BMP/TGA
   * @return true si chargement réussi, false sinon
   *
   * @post Si succès : texture_ contient l'image, métadonnées remplies
   * @post Si échec : texture_ reste invalide
   *
   * @details Formats supportés : PNG, JPG, BMP, TGA, GIF
   * La texture est automatiquement uploadée en VRAM (OpenGL).
   *
   * @complexity O(n) avec n = nombre de pixels
   */
  bool loadFromFile(const std::string& path);

  /**
   * @brief Active la texture pour le rendu OpenGL
   * @pre loadFromFile() a réussi
   * @post La texture est bindée sur GL_TEXTURE_2D
   *
   * @details À appeler avant de dessiner des primitives avec coordonnées UV.
   * Doit être suivi de unbind() après le rendu.
   */
  void bind() const;

  /**
   * @brief Désactive la texture OpenGL
   * @post GL_TEXTURE_2D est unbindé
   */
  void unbind() const;

  /**
   * @brief Obtient le chemin complet du fichier source
   * @return Chemin absolu vers le fichier image
   */
  const std::string& getPath() const {
    return path_;
  }

  /**
   * @brief Obtient le nom du fichier (sans chemin)
   * @return Nom du fichier (ex: "wood.png")
   */
  const std::string& getName() const {
    return name_;
  }

  /**
   * @brief Définit le nom de la texture
   * @param name Nouveau nom
   */
  void setName(const std::string& name) {
    name_ = name;
  }

  /**
   * @brief Obtient la taille de la texture
   * @return Vecteur (width, height) en pixels
   */
  glm::ivec2 getSize() const {
    return size_;
  }

  /**
   * @brief Obtient la largeur de la texture
   * @return Largeur en pixels
   */
  int getWidth() const {
    return size_.x;
  }

  /**
   * @brief Obtient la hauteur de la texture
   * @return Hauteur en pixels
   */
  int getHeight() const {
    return size_.y;
  }

  /**
   * @brief Obtient la texture OpenFrameworks sous-jacente
   * @return Référence constante vers ofTexture
   * @note Utile pour interopérabilité avec code OF existant
   */
  const ofTexture& getOFTexture() const {
    return texture_;
  }

  // Mutable access for procedural texture generation (use with care)
  ofTexture& getMutableOFTexture() {
    return texture_;
  }

  /**
   * @brief Teste si la texture est valide
   * @return true si la texture a été chargée avec succès
   */
  bool isAllocated() const {
    return texture_.isAllocated();
  }

private:
  std::string path_;  ///< Chemin complet vers le fichier
  std::string name_;  ///< Nom du fichier (ex: "wood.png")
  ofTexture texture_; ///< Texture OpenFrameworks
  glm::ivec2 size_;   ///< Taille (width, height) en pixels
};

} // namespace render
