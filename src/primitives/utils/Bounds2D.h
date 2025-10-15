/**
 * @file Bounds2D.h
 * @brief Boîte englobante 2D alignée sur les axes (AABB - Axis-Aligned Bounding Box)
 * @date 2025-01-13
 */

#pragma once
#include <algorithm>
#include <glm/glm.hpp>

namespace scene {

/**
 * @struct Bounds2D
 * @brief Boîte englobante 2D rectangulaire alignée sur les axes
 *
 * @details Structure légère pour représenter des rectangles de collision/sélection.
 * Utilise la convention (x, y, w, h) où (x, y) est le coin supérieur gauche.
 *
 * Cas d'usage :
 * - Collision detection 2D
 * - Sélection par rectangle (drag)
 * - Culling de rendu
 * - Hit-testing
 *
 * @note Toutes les méthodes sont const-correct et inline pour performance
 */
struct Bounds2D {
  float x = 0; ///< Position X du coin supérieur gauche
  float y = 0; ///< Position Y du coin supérieur gauche
  float w = 0; ///< Largeur (peut être 0 pour bounds invalides)
  float h = 0; ///< Hauteur (peut être 0 pour bounds invalides)

  /**
   * @brief Retourne la coordonnée X du bord gauche
   * @return Position X du bord gauche (= x)
   */
  float left() const {
    return x;
  }

  /**
   * @brief Retourne la coordonnée X du bord droit
   * @return Position X du bord droit (= x + w)
   */
  float right() const {
    return x + w;
  }

  /**
   * @brief Retourne la coordonnée Y du bord supérieur
   * @return Position Y du bord supérieur (= y)
   */
  float top() const {
    return y;
  }

  /**
   * @brief Retourne la coordonnée Y du bord inférieur
   * @return Position Y du bord inférieur (= y + h)
   */
  float bottom() const {
    return y + h;
  }

  /**
   * @brief Retourne le coin supérieur gauche
   * @return vec2(left, top)
   */
  glm::vec2 min() const {
    return {left(), top()};
  }

  /**
   * @brief Retourne le coin inférieur droit
   * @return vec2(right, bottom)
   */
  glm::vec2 max() const {
    return {right(), bottom()};
  }

  /**
   * @brief Calcule le centre du rectangle
   * @return Centre en coordonnées 2D
   */
  glm::vec2 center() const {
    return {x + w * 0.5f, y + h * 0.5f};
  }

  /**
   * @brief Teste si un point est contenu dans le rectangle
   * @param p Point à tester
   * @return true si p est à l'intérieur (bords inclus)
   * @complexity O(1)
   */
  bool contains(glm::vec2 p) const {
    return p.x >= left() && p.x <= right() && p.y >= top() && p.y <= bottom();
  }

  /**
   * @brief Retourne la largeur du rectangle
   * @return Largeur (w)
   */
  float width() const {
    return w;
  }

  /**
   * @brief Retourne la hauteur du rectangle
   * @return Hauteur (h)
   */
  float height() const {
    return h;
  }

  /**
   * @brief Teste l'intersection avec un autre rectangle
   * @param other Rectangle à tester
   * @return true si les rectangles se chevauchent (bords inclus)
   * @complexity O(1)
   * @note Utilise le test SAT (Separating Axis Theorem) optimisé
   */
  bool intersects(const Bounds2D& other) const {
    return !(right() < other.left() || left() > other.right() || bottom() < other.top()
             || top() > other.bottom());
  }

  /**
   * @brief Étend le rectangle pour inclure un point
   * @param p Point à inclure
   * @post Le rectangle contient p (bounds.contains(p) == true)
   * @note Si bounds invalides (w ou h <= 0), initialise autour du point
   * @complexity O(1)
   */
  void expandToInclude(glm::vec2 p) {
    // Si bounds invalides (initialisées), créer à partir du point
    if (w <= 0 || h <= 0) {
      x = p.x;
      y = p.y;
      w = 0.001f; // Petite taille non-nulle pour indiquer l'initialisation
      h = 0.001f;
      return;
    }
    float minX = std::min(left(), p.x);
    float minY = std::min(top(), p.y);
    float maxX = std::max(right(), p.x);
    float maxY = std::max(bottom(), p.y);
    x = minX;
    y = minY;
    w = maxX - minX;
    h = maxY - minY;
  }

  /**
   * @brief Crée un Bounds2D depuis deux coins (min et max)
   * @param mn Coin supérieur gauche (minimum)
   * @param mx Coin inférieur droit (maximum)
   * @return Bounds2D représentant le rectangle [mn, mx]
   * @pre mn.x <= mx.x && mn.y <= mx.y
   */
  static Bounds2D fromMinMax(glm::vec2 mn, glm::vec2 mx) {
    return {mn.x, mn.y, mx.x - mn.x, mx.y - mn.y};
  }

  /**
   * @brief Crée un Bounds2D centré avec une taille donnée
   * @param center Centre du rectangle
   * @param size Dimensions (width, height)
   * @return Bounds2D centré sur `center` avec dimensions `size`
   * @note Utile pour créer des bounds symétriques (ex: objets centrés)
   */
  static Bounds2D fromCenterSize(glm::vec2 center, glm::vec2 size) {
    return {center.x - size.x * 0.5f, center.y - size.y * 0.5f, size.x, size.y};
  }
};

} // namespace scene
