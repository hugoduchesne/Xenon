/**
 * @file Bounds3D.h
 * @brief Boîte englobante 3D alignée sur les axes (AABB - Axis-Aligned Bounding Box)
 * @date 2025-01-13
 */

#pragma once

#include <algorithm>
#include <glm/glm.hpp>
#include <limits>

namespace scene {

/**
 * @struct Bounds3D
 * @brief Boîte englobante 3D alignée sur les axes
 *
 * @details Structure pour représenter des volumes de collision/sélection en 3D.
 * Utilise la représentation min/max (deux coins opposés du cube).
 *
 * Cas d'usage :
 * - Collision detection 3D
 * - Frustum culling
 * - Sélection d'objets 3D
 * - Hit-testing volumétrique
 * - Calcul de bounds de scène
 *
 * @note Par défaut, bounds3D est **invalide** (min > max) pour détecter
 *       les bounds non initialisés. Utiliser isValid() pour vérifier.
 * @note Toutes les méthodes sont const-correct et inline pour performance
 */
struct Bounds3D {
  glm::vec3 min = glm::vec3(std::numeric_limits<float>::max());    ///< Coin minimal (x_min, y_min, z_min)
  glm::vec3 max = glm::vec3(std::numeric_limits<float>::lowest()); ///< Coin maximal (x_max, y_max, z_max)

  /**
   * @brief Constructeur par défaut (bounds invalides)
   * @post isValid() == false (min > max sur tous les axes)
   * @note Permet de détecter les bounds non initialisés
   */
  Bounds3D() = default;

  /**
   * @brief Constructeur depuis deux coins (min et max)
   * @param min Coin minimal
   * @param max Coin maximal
   * @pre min.x <= max.x && min.y <= max.y && min.z <= max.z
   */
  Bounds3D(const glm::vec3& min, const glm::vec3& max) : min(min), max(max) {}

  /**
   * @brief Vérifie si les bounds sont valides
   * @return true si min <= max sur tous les axes
   * @note Bounds invalides sont utiles pour détecter des bounds non initialisés
   */
  bool isValid() const {
    return min.x <= max.x && min.y <= max.y && min.z <= max.z;
  }

  /**
   * @brief Calcule le centre du volume
   * @return Centre en coordonnées 3D
   * @pre isValid() == true
   */
  glm::vec3 center() const {
    return (min + max) * 0.5f;
  }

  /**
   * @brief Calcule les dimensions du volume
   * @return Vecteur (width, height, depth)
   * @pre isValid() == true
   */
  glm::vec3 size() const {
    return max - min;
  }

  /**
   * @brief Retourne la largeur (dimension X)
   * @return Largeur du volume (max.x - min.x)
   * @pre isValid() == true
   */
  float width() const {
    return max.x - min.x;
  }

  /**
   * @brief Retourne la hauteur (dimension Y)
   * @return Hauteur du volume (max.y - min.y)
   * @pre isValid() == true
   */
  float height() const {
    return max.y - min.y;
  }

  /**
   * @brief Retourne la profondeur (dimension Z)
   * @return Profondeur du volume (max.z - min.z)
   * @pre isValid() == true
   */
  float depth() const {
    return max.z - min.z;
  }

  /**
   * @brief Teste si un point est contenu dans le volume
   * @param point Point à tester
   * @return true si point est à l'intérieur (faces incluses)
   * @complexity O(1)
   */
  bool contains(const glm::vec3& point) const {
    return point.x >= min.x && point.x <= max.x && point.y >= min.y && point.y <= max.y && point.z >= min.z
           && point.z <= max.z;
  }

  /**
   * @brief Teste l'intersection avec un autre volume
   * @param other Volume à tester
   * @return true si les volumes se chevauchent (faces incluses)
   * @complexity O(1)
   * @note Utilise le test SAT (Separating Axis Theorem) optimisé pour AABB
   */
  bool intersects(const Bounds3D& other) const {
    return (min.x <= other.max.x && max.x >= other.min.x) && (min.y <= other.max.y && max.y >= other.min.y)
           && (min.z <= other.max.z && max.z >= other.min.z);
  }

  /**
   * @brief Étend le volume pour inclure un point
   * @param point Point à inclure
   * @post Le volume contient point (bounds.contains(point) == true)
   * @complexity O(1)
   * @note Si bounds invalides, initialise autour du point
   */
  void expandToInclude(const glm::vec3& point) {
    min.x = std::min(min.x, point.x);
    min.y = std::min(min.y, point.y);
    min.z = std::min(min.z, point.z);
    max.x = std::max(max.x, point.x);
    max.y = std::max(max.y, point.y);
    max.z = std::max(max.z, point.z);
  }

  /**
   * @brief Étend le volume pour inclure un autre volume
   * @param other Volume à inclure
   * @post Le volume contient tous les points de other
   * @complexity O(1)
   * @note Équivalent à expandToInclude(other.min) + expandToInclude(other.max)
   */
  void expandToInclude(const Bounds3D& other) {
    expandToInclude(other.min);
    expandToInclude(other.max);
  }

  /**
   * @brief Crée un Bounds3D centré avec une taille donnée
   * @param center Centre du volume
   * @param size Dimensions (width, height, depth)
   * @return Bounds3D centré sur `center` avec dimensions `size`
   * @note Utile pour créer des bounds symétriques (ex: primitives centrées)
   */
  static Bounds3D fromCenterSize(const glm::vec3& center, const glm::vec3& size) {
    glm::vec3 halfSize = size * 0.5f;
    return Bounds3D(center - halfSize, center + halfSize);
  }

  /**
   * @brief Crée un Bounds3D depuis deux coins (min et max)
   * @param min Coin minimal
   * @param max Coin maximal
   * @return Bounds3D représentant le volume [min, max]
   * @pre min.x <= max.x && min.y <= max.y && min.z <= max.z
   */
  static Bounds3D fromMinMax(const glm::vec3& min, const glm::vec3& max) {
    return Bounds3D(min, max);
  }
};

} // namespace scene
