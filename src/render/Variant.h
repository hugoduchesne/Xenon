/**
 * @file Variant.h
 * @brief Système de variants visuels (Material + Paramètres géométriques)
 * @date 2025-01-17
 */

#pragma once

#include "Material.h"

#include <memory>
#include <string>
#include <vector>

// Forward declarations
namespace scene {
class Object3D;
}

namespace rendering {

/**
 * @struct Variant
 * @brief Variant visuel combinant matériau et paramètres géométriques
 *
 * @details Un variant définit l'apparence visuelle d'un objet 3D.
 * Il peut être appliqué à n'importe quel Object3D pour changer son apparence.
 *
 * Cas d'usage :
 * - Créer plusieurs instances visuellement différentes d'un même modèle
 * - Basculer rapidement entre différents styles visuels
 * - Créer des presets réutilisables
 *
 * @note Les variants ne modifient PAS la géométrie de base,
 * seulement l'apparence visuelle (couleurs, shininess, wireframe).
 */
struct Variant {
  std::string name;  ///< Nom du variant (ex: "Metal", "Plastic")
  Material material; ///< Matériau associé

  /**
   * @struct GeometryParams
   * @brief Paramètres géométriques optionnels
   *
   * @details Ces paramètres permettent d'ajuster visuellement la géométrie
   * sans changer le type d'objet. Tous les paramètres ont des valeurs par défaut.
   */
  struct GeometryParams {
    float scale = 1.0f;       ///< Multiplicateur de taille (1.0 = normal)
    int subdivisions = 1;     ///< Niveau de subdivision (1 = base)
    float deformation = 0.0f; ///< Déformation procédurale (0.0 = aucune)
  } geometry;

  /**
   * @brief Constructeur par défaut
   */
  Variant() = default;

  /**
   * @brief Constructeur avec nom et matériau
   * @param name Nom du variant
   * @param mat Matériau à utiliser
   */
  Variant(const std::string& name, const Material& mat) : name(name), material(mat) {}

  /**
   * @brief Applique le variant à un objet 3D
   * @param obj Pointeur vers l'objet à modifier
   *
   * @pre obj != nullptr
   * @post L'objet a les propriétés visuelles du variant
   *
   * @details Applique le matériau et les paramètres géométriques.
   * Les paramètres géométriques sont appliqués via setLocalScale().
   */
  void applyTo(scene::Object3D* obj) const;

  // ========== PRESETS PRÉDÉFINIS ==========

  /**
   * @brief Variant métallique (brillant, reflets forts)
   */
  static Variant Metal();

  /**
   * @brief Variant plastique (mat, reflets moyens)
   */
  static Variant Plastic();

  /**
   * @brief Variant or (doré, brillant)
   */
  static Variant Gold();

  /**
   * @brief Variant wireframe (fil de fer)
   */
  static Variant Wireframe();

  /**
   * @brief Variant verre (transparent, brillant)
   */
  static Variant Glass();

  /**
   * @brief Variant néon (émissif, brillant)
   */
  static Variant Neon();

  /**
   * @brief Variant cartoon (flat shading, contours)
   */
  static Variant Cartoon();

  /**
   * @brief Variant pierre (gris, mat)
   */
  static Variant Stone();

  /**
   * @brief Variant bois (marron, chaleureux)
   */
  static Variant Wood();

  /**
   * @brief Variant par défaut
   */
  static Variant Default();

  /**
   * @brief Retourne tous les presets disponibles
   * @return Vecteur contenant tous les variants prédéfinis
   */
  static std::vector<Variant> getAllPresets();
};

} // namespace rendering
