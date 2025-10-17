#pragma once

#include <glm/glm.hpp>
#include <ofColor.h>

// Forward declaration
class ofCamera;

namespace tools {

// ========== Constantes de Gizmo (Lot G) ==========

/// @brief Tolérance de sélection pour le hit test (pixels)
constexpr float kGizmoHitThreshold = 15.0f;

/// @brief Taille par défaut du gizmo (pixels)
constexpr float kGizmoDefaultSize = 50.0f;

/// @brief Rayon par défaut pour le gizmo de rotation (pixels)
constexpr float kGizmoRotateRadius = 60.0f;

/// @brief Taille du point central du gizmo (pixels)
constexpr float kGizmoCenterSize = 8.0f;

/// @brief Épaisseur des lignes du gizmo (pixels)
constexpr float kGizmoLineWidth = 3.0f;

/// @brief Taille de la pointe de flèche (pixels)
constexpr float kGizmoArrowSize = 15.0f;

/// @brief Taille de la pointe de flèche 2D (pixels)
constexpr float kGizmoArrowSize2D = 12.0f;

/// @brief Taille des cubes au bout des axes de scale (pixels)
constexpr float kGizmoCubeSize = 8.0f;

/**
 * @enum GizmoMode
 * @brief Mode du gizmo (quel type de manipulation)
 */
enum class GizmoMode { Translate, Rotate, Scale };

/**
 * @enum GizmoType
 * @brief Type d'axe de gizmo (pour hit testing)
 */
enum class GizmoType {
  None,
  TranslateX,
  TranslateY,
  TranslateZ,
  RotateX,
  RotateY,
  RotateZ,
  ScaleX,
  ScaleY,
  ScaleZ
};

/**
 * @class Gizmo
 * @brief Gizmo 3D pour la manipulation visuelle d'objets
 *
 * @details Affiche des axes X/Y/Z colorés (rouge/vert/bleu) pour déplacer, rotater ou scaler.
 * Supporte le hit testing pour détecter l'axe cliqué.
 *
 * @note Utilise ofDrawArrow, ofDrawCircle, ofDrawCube pour le rendu
 */
class Gizmo {
public:
  Gizmo();

  /**
   * @brief Dessine un gizmo de translation (3 flèches)
   * @param position Position monde du gizmo
   * @param size Taille des flèches (pixels)
   */
  void drawTranslate(const glm::vec3& position, float size = kGizmoDefaultSize);

  /**
   * @brief Dessine un gizmo de rotation (3 cercles)
   * @param position Position monde du gizmo
   * @param radius Rayon des cercles (pixels)
   */
  void drawRotate(const glm::vec3& position, float radius = kGizmoRotateRadius);

  /**
   * @brief Dessine un gizmo d'échelle (3 cubes)
   * @param position Position monde du gizmo
   * @param size Taille des cubes (pixels)
   */
  void drawScale(const glm::vec3& position, float size = kGizmoDefaultSize);

  /**
   * @brief Test de collision avec un axe du gizmo
   * @param mode Mode du gizmo (Translate, Rotate, Scale)
   * @param screenPos Position écran de la souris (pixels)
   * @param gizmoPos Position monde 3D du gizmo
   * @param size Taille du gizmo (pixels)
   * @param camera Caméra pour la projection 3D→2D (nullptr = projection simple XY)
   * @param viewportHeight Hauteur du viewport actif (pour conversion Y, défaut = fenêtre complète)
   * @return Type d'axe cliqué (None si aucun)
   * @complexity O(1) - teste les 3 axes
   */
  GizmoType hitTest(GizmoMode mode,
                    const glm::vec2& screenPos,
                    const glm::vec3& gizmoPos,
                    float size = kGizmoDefaultSize,
                    const ofCamera* camera = nullptr,
                    float viewportHeight = 0.0f) const;

  // Couleurs des axes
  static ofColor colorX() {
    return ofColor(255, 0, 0);
  } // Rouge pour X

  static ofColor colorY() {
    return ofColor(0, 255, 0);
  } // Vert pour Y

  static ofColor colorZ() {
    return ofColor(0, 100, 255);
  } // Bleu pour Z

private:
  void drawArrow(const glm::vec3& start,
                 const glm::vec3& end,
                 const ofColor& color,
                 float thickness = kGizmoLineWidth);
  void drawArrow2D(const glm::vec2& start,
                   const glm::vec2& end,
                   const ofColor& color,
                   float thickness = kGizmoLineWidth);
  void drawCircle(const glm::vec3& center, const glm::vec3& normal, float radius, const ofColor& color);
  void drawCube(const glm::vec3& position, float size, const ofColor& color);
};

} // namespace tools
