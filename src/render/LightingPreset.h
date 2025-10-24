/**
 * @file LightingPreset.h
 * @brief Définit les presets d'éclairage pour le rendu 3D moderne
 * @date 2025-10-23
 */

#pragma once

#include <glm/glm.hpp>
#include <string>

namespace render {

/**
 * @enum LightingMode
 * @brief Type de preset d'éclairage
 */
enum class LightingMode {
  LEGACY,        ///< ofLight 3-point lighting (ancien système)
  CLASSIC,       ///< Blinn-Phong + hémisphérique + rim (lisible, moderne)
  NORMALS_DEBUG, ///< Visualisation des normales en couleurs (debug)
  MATCAP,        ///< MatCap lookup (pas encore implémenté)
  PBR_LIGHT,     ///< PBR simplifié (pas encore implémenté)
  FLAT           ///< Aucun éclairage (couleur flat pour vues ortho)
};

/**
 * @struct ClassicLightingConfig
 * @brief Configuration pour le preset "Classic" (Blinn-Phong moderne)
 *
 * @details Paramètres pour un éclairage lisible et doux comme Blender/Unreal:
 * - Lumière directionnelle douce (key light)
 * - Ambiante hémisphérique (ciel/sol)
 * - Rim light subtil (contours)
 * - Spéculaire modéré (pas de hotspots agressifs)
 */
struct ClassicLightingConfig {
  // Directionnelle (key light)
  glm::vec3 lightDir = glm::normalize(glm::vec3(-0.3f, -1.0f, -0.2f));
  glm::vec3 lightColor = glm::vec3(1.0f, 1.0f, 1.0f);

  // Ambiante hémisphérique (ciel/sol)
  glm::vec3 skyColor = glm::vec3(0.6f, 0.65f, 0.75f);    // Bleu-gris plus clair (plus de contraste)
  glm::vec3 groundColor = glm::vec3(0.15f, 0.15f, 0.2f); // Sol plus sombre (plus de contraste)

  // Matériau par défaut
  glm::vec3 baseColor = glm::vec3(0.8f, 0.8f, 0.8f);
  float specular = 0.25f;    // Intensité spéculaire modérée
  float shininess = 64.0f;   // Brillance moyenne
  float rimStrength = 0.15f; // Rim subtil pour détacher les silhouettes

  /**
   * @brief Crée une configuration par défaut (éditeur moderne)
   * @return Configuration optimisée pour un viewport 3D
   */
  static ClassicLightingConfig Default() {
    return ClassicLightingConfig{};
  }

  /**
   * @brief Configuration douce (moins de contraste)
   * @return Configuration avec éclairage très doux
   */
  static ClassicLightingConfig Soft() {
    ClassicLightingConfig cfg;
    cfg.lightColor = glm::vec3(0.8f, 0.8f, 0.8f);
    cfg.skyColor = glm::vec3(0.6f, 0.65f, 0.75f);
    cfg.specular = 0.15f;
    cfg.rimStrength = 0.05f;
    return cfg;
  }

  /**
   * @brief Configuration contrastée (plus dramatique)
   * @return Configuration avec plus de contraste
   */
  static ClassicLightingConfig Dramatic() {
    ClassicLightingConfig cfg;
    cfg.lightDir = glm::normalize(glm::vec3(-0.5f, -1.2f, -0.3f));
    cfg.lightColor = glm::vec3(1.2f, 1.2f, 1.2f);
    cfg.skyColor = glm::vec3(0.4f, 0.45f, 0.55f);
    cfg.groundColor = glm::vec3(0.1f, 0.1f, 0.15f);
    cfg.specular = 0.35f;
    cfg.rimStrength = 0.15f;
    return cfg;
  }
};

/**
 * @brief Retourne le nom lisible d'un mode d'éclairage
 * @param mode Mode d'éclairage
 * @return Nom du mode (ex: "Classic", "MatCap")
 */
inline std::string getLightingModeName(LightingMode mode) {
  switch (mode) {
  case LightingMode::LEGACY:
    return "Legacy (ofLight)";
  case LightingMode::CLASSIC:
    return "Classic (Blinn-Phong)";
  case LightingMode::NORMALS_DEBUG:
    return "Normals Debug";
  case LightingMode::MATCAP:
    return "MatCap (Studio)";
  case LightingMode::PBR_LIGHT:
    return "PBR Light";
  case LightingMode::FLAT:
    return "Flat (No Lighting)";
  default:
    return "Unknown";
  }
}

} // namespace render
