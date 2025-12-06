/**
 * @file RenderPanel.h
 * @brief Panel UI pour configurer le système de rendu et d'éclairage
 * @date 2025-10-23
 */

#pragma once

#include "UIManager.h"
#include "ofxGui.h"
#include "render/LightingPreset.h"

#include <functional>
#include <memory>

// Forward declarations
namespace render {
class Renderer;
class ShaderManager;
} // namespace render

namespace ui {

/**
 * @class RenderPanel
 * @brief Interface utilisateur pour configurer le rendu et l'éclairage
 *
 * @details Permet de:
 * - Activer/désactiver l'éclairage
 * - Choisir entre Legacy (ofLight) et Custom Shaders
 * - Configurer les paramètres du preset Classic
 * - Recharger les shaders (hot-reload)
 */
class RenderPanel : public UIPanel {
public:
  /**
   * @brief Constructeur
   * @param x Position X du panel
   * @param y Position Y du panel
   * @param renderer Référence au Renderer (pour accéder au ShaderManager)
   */
  RenderPanel(float x, float y, render::Renderer* renderer);

  /**
   * @brief Configure le panel (appelé par UIManager)
   * @post Tous les contrôles sont initialisés
   */
  void setup() override;

  /**
   * @brief Met à jour le panel (appelé par UIManager)
   */
  void update() override;

  /**
   * @brief Affiche le panel (appelé par UIManager)
   */
  void draw() override;

private:
  render::Renderer* renderer_; // Non-owning pointer

  // --- Paramètres globaux d'éclairage ---
  ofxLabel generalLabel_;
  ofxButton reloadShadersBtn_;

  // --- Mode d'éclairage ---
  ofxLabel modeLabel_;
  ofxButton legacyModeBtn_;
  ofxButton classicModeBtn_;
  ofxButton debugModeBtn_; // Visualisation des normales
  ofxButton flatModeBtn_;

  // --- Paramètres Classic (Blinn-Phong) ---
  ofxLabel classicLabel_;
  ofParameter<glm::vec3> lightDirParam_;
  ofParameter<ofColor> lightColorParam_;
  ofParameter<ofColor> skyColorParam_;
  ofParameter<ofColor> groundColorParam_;
  ofParameter<float> rimStrengthParam_;

  // --- Post-Processing (Tone Mapping) ---
  ofxLabel postProcessLabel_;
  ofxToggle toneMappingToggle_;
  ofParameter<float> toneMappingExposureParam_;

  // --- Cubemap / Skybox ---
  ofxLabel cubemapLabel_;
  ofParameter<int> cubemapIndexParam_;  // 0 or 1
  ofxButton switchCubemapBtn_;

  // --- Presets Classic ---
  ofxLabel presetsLabel_;
  ofxButton presetDefaultBtn_;
  ofxButton presetSoftBtn_;
  ofxButton presetDramaticBtn_;

  // --- État ---
  bool ignoreFirstClickReload_ = true;
  bool ignoreFirstClickLegacy_ = true;
  bool ignoreFirstClickClassic_ = true;
  bool ignoreFirstClickDebug_ = true;
  bool ignoreFirstClickFlat_ = true;
  bool ignoreFirstClickPresetDefault_ = true;
  bool ignoreFirstClickPresetSoft_ = true;
  bool ignoreFirstClickPresetDramatic_ = true;
  bool ignoreFirstClickSwitchCubemap_ = true;  // ✅ NEW

  // --- Callbacks internes ---
  void onReloadShaders();
  void onLegacyMode();
  void onClassicMode();
  void onDebugMode();
  void onFlatMode();
  void onPresetDefault();
  void onPresetSoft();
  void onPresetDramatic();
  void onSwitchCubemap();  // ✅ NEW

  // Callbacks pour tone mapping
  void onToneMappingToggle(bool& value);
  void onToneMappingExposureChanged(float& value);

  // Callbacks pour les paramètres Classic (temps réel)
  void onLightDirChanged(glm::vec3& value);
  void onLightColorChanged(ofColor& value);
  void onSkyColorChanged(ofColor& value);
  void onGroundColorChanged(ofColor& value);
  void onRimStrengthChanged(float& value);

  /**
   * @brief Met à jour les paramètres UI depuis le ShaderManager
   */
  void updateUIFromShaderManager();

  /**
   * @brief Applique les paramètres UI au ShaderManager
   */
  void applyUIToShaderManager();
};

} // namespace ui
