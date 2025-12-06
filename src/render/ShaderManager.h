/**
 * @file ShaderManager.h
 * @brief Gère les shaders personnalisés et les presets d'éclairage
 * @date 2025-10-23
 */

#pragma once

#include "LightingPreset.h"
#include "ofShader.h"

#include <glm/glm.hpp>
#include <memory>
#include <string>

namespace render {

/**
 * @class ShaderManager
 * @brief Responsable de la gestion des shaders et des presets d'éclairage
 *
 * @details Gère:
 * - Chargement des shaders GLSL
 * - Basculement entre modes d'éclairage (Legacy, Classic, MatCap, etc.)
 * - Configuration des uniformes de shaders
 * - Faible couplage avec le Renderer (pas de dépendance forte)
 *
 * @note Suit le pattern Strategy pour les différents modes d'éclairage
 */
class ShaderManager {
public:
  /**
   * @brief Constructeur par défaut
   * @post Aucun shader chargé (appeler setup() ensuite)
   */
  ShaderManager();

  /**
   * @brief Charge tous les shaders nécessaires
   * @return true si tous les shaders ont été chargés avec succès
   * @post Mode par défaut = CLASSIC
   */
  bool setup();

  /**
   * @brief Change le mode d'éclairage actif
   * @param mode Nouveau mode d'éclairage
   * @post Le mode actif est changé (si valide)
   */
  void setLightingMode(LightingMode mode);

  /**
   * @brief Obtient le mode d'éclairage actif
   * @return Mode d'éclairage actuel
   */
  LightingMode getLightingMode() const {
    return currentMode_;
  }

  /**
   * @brief Obtient la configuration Classic actuelle
   * @return Référence à la configuration
   */
  ClassicLightingConfig& getClassicConfig() {
    return classicConfig_;
  }

  /**
   * @brief Obtient la configuration Classic (const)
   * @return Référence const à la configuration
   */
  const ClassicLightingConfig& getClassicConfig() const {
    return classicConfig_;
  }

  /**
   * @brief Applique la configuration Classic à partir d'un preset
   * @param config Configuration à appliquer
   */
  void setClassicConfig(const ClassicLightingConfig& config) {
    classicConfig_ = config;
  }

  /**
   * @brief Active le shader pour le rendu (à appeler avant draw)
   * @param modelMatrix Matrice modèle de l'objet
   * @param viewMatrix Matrice vue de la caméra
   * @param projectionMatrix Matrice projection
   * @param cameraPos Position de la caméra (world space)
   * @pre Le mode d'éclairage doit être configuré
   * @post Le shader actif est bindé avec les uniformes configurés
   */
  void begin(const glm::mat4& modelMatrix,
             const glm::mat4& viewMatrix,
             const glm::mat4& projectionMatrix,
             const glm::vec3& cameraPos);

  /**
   * @brief Désactive le shader actif
   * @post Shader unbind
   */
  void end();

  /**
   * @brief Configure les uniformes de matériau pour l'objet courant
   * @param baseColor Couleur de base (albedo)
   * @param specular Intensité spéculaire (0..1)
   * @param shininess Brillance (8..256)
   * @pre Le shader doit être actif (begin() appelé)
   */
  void setMaterialUniforms(const glm::vec3& baseColor, float specular, float shininess);

  /**
   * @brief Configure les uniformes de réflection pour l'objet courant
   * @param reflectivity Intensité de la réflection (0.0 = mat, 1.0 = miroir)
   * @pre Le shader doit être actif (begin() appelé)
   */
  void setReflectionUniforms(float reflectivity);

  /**
   * @brief Définit le cubemap d'environnement pour les réflections
   * @param cubemapTextureID OpenGL texture ID du cubemap
   */
  void setEnvironmentCubemap(unsigned int cubemapTextureID) {
    environmentCubemapID_ = cubemapTextureID;
  }

  /**
   * @brief Vérifie si le mode actuel nécessite un shader
   * @return true si un shader est utilisé (Classic, MatCap, PBR)
   */
  bool usesShader() const;

  /**
   * @brief Recharge les shaders depuis le disque (pour hot-reload)
   * @return true si le rechargement a réussi
   */
  bool reload();

private:
  LightingMode currentMode_ = LightingMode::CLASSIC;

  // Shaders
  ofShader classicShader_;
  ofShader debugShader_; // Pour visualiser les normales
  // ofShader matCapShader_;  // Pour plus tard
  // ofShader pbrShader_;     // Pour plus tard

  // Configurations
  ClassicLightingConfig classicConfig_;

  // Environment cubemap for reflections
  unsigned int environmentCubemapID_ = 0;

  /**
   * @brief Charge le shader Classic
   * @return true si chargé avec succès
   */
  bool loadClassicShader();

  /**
   * @brief Charge le shader Debug (normales)
   * @return true si chargé avec succès
   */
  bool loadDebugShader();

  /**
   * @brief Configure les uniformes du shader Classic
   * @param modelMatrix Matrice modèle
   * @param viewMatrix Matrice vue
   * @param projectionMatrix Matrice projection
   * @param cameraPos Position caméra
   */
  void setupClassicUniforms(const glm::mat4& modelMatrix,
                            const glm::mat4& viewMatrix,
                            const glm::mat4& projectionMatrix,
                            const glm::vec3& cameraPos);
};

} // namespace render
