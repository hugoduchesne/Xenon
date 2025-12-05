/**
 * @file RenderPanel.cpp
 * @brief Implémentation de RenderPanel
 * @date 2025-10-23
 */

#include "RenderPanel.h"

#include "ofLog.h"
#include "render/Renderer.h"
#include "render/ShaderManager.h"

namespace ui {

RenderPanel::RenderPanel(float x, float y, render::Renderer* renderer)
    : UIPanel("Render", x, y, 320, 700), renderer_(renderer) {}

void RenderPanel::setup() {
  guiPanel_.setup("💡 Render & Lighting", "", bounds_.x, bounds_.y);

  // ========== GENERAL ==========
  generalLabel_.setup("— General —", "");
  guiPanel_.add(&generalLabel_);

  reloadShadersBtn_.setup("🔄 Reload Shaders");
  reloadShadersBtn_.addListener(this, &RenderPanel::onReloadShaders);
  guiPanel_.add(&reloadShadersBtn_);

  // ========== LIGHTING MODE ==========
  modeLabel_.setup("— Mode —", "");
  guiPanel_.add(&modeLabel_);

  legacyModeBtn_.setup("Legacy (ofLight)");
  legacyModeBtn_.addListener(this, &RenderPanel::onLegacyMode);
  guiPanel_.add(&legacyModeBtn_);

  classicModeBtn_.setup("Classic (Blinn-Phong)");
  classicModeBtn_.addListener(this, &RenderPanel::onClassicMode);
  guiPanel_.add(&classicModeBtn_);

  debugModeBtn_.setup("Debug (Normals)");
  debugModeBtn_.addListener(this, &RenderPanel::onDebugMode);
  guiPanel_.add(&debugModeBtn_);

  flatModeBtn_.setup("Flat (No Lighting)");
  flatModeBtn_.addListener(this, &RenderPanel::onFlatMode);
  guiPanel_.add(&flatModeBtn_);

  // ========== CLASSIC PARAMETERS ==========
  classicLabel_.setup("— Classic Parameters —", "");
  guiPanel_.add(&classicLabel_);

  // lightDirParam_.set("Light Direction", glm::vec3(-0.3f, -1.0f, -0.2f), glm::vec3(-2, -2, -2), glm::vec3(2,
  // 2, 2)); guiPanel_.add(lightDirParam_);

  lightColorParam_.set("Light Color", ofColor(255, 255, 255));
  guiPanel_.add(lightColorParam_);

  skyColorParam_.set("Sky", ofColor(153, 166, 191)); // ~0.6, 0.65, 0.75
  guiPanel_.add(skyColorParam_);

  groundColorParam_.set("Ground", ofColor(38, 38, 51)); // ~0.15, 0.15, 0.2
  guiPanel_.add(groundColorParam_);

  rimStrengthParam_.set("Rim Light", 0.15f, 0.0f, 0.5f);
  guiPanel_.add(rimStrengthParam_);

  // Listeners pour mettre à jour le shader en temps réel
  // lightDirParam_.addListener(this, &RenderPanel::onLightDirChanged);
  lightColorParam_.addListener(this, &RenderPanel::onLightColorChanged);
  skyColorParam_.addListener(this, &RenderPanel::onSkyColorChanged);
  groundColorParam_.addListener(this, &RenderPanel::onGroundColorChanged);
  rimStrengthParam_.addListener(this, &RenderPanel::onRimStrengthChanged);

  // ========== POST-PROCESSING (TONE MAPPING) ==========
  postProcessLabel_.setup("— Post-Processing —", "");
  guiPanel_.add(&postProcessLabel_);

  toneMappingToggle_.setup("Enable Tone Mapping", false);
  toneMappingToggle_.addListener(this, &RenderPanel::onToneMappingToggle);
  guiPanel_.add(&toneMappingToggle_);

  toneMappingExposureParam_.set("Exposure", 1.0f, 0.1f, 4.0f);
  toneMappingExposureParam_.addListener(this, &RenderPanel::onToneMappingExposureChanged);
  guiPanel_.add(toneMappingExposureParam_);

  // ========== PRESETS ==========
  presetsLabel_.setup("— Presets —", "");
  guiPanel_.add(&presetsLabel_);

  presetDefaultBtn_.setup("Default (Modern Editor)");
  presetDefaultBtn_.addListener(this, &RenderPanel::onPresetDefault);
  guiPanel_.add(&presetDefaultBtn_);

  presetSoftBtn_.setup("Soft");
  presetSoftBtn_.addListener(this, &RenderPanel::onPresetSoft);
  guiPanel_.add(&presetSoftBtn_);

  presetDramaticBtn_.setup("Dramatic");
  presetDramaticBtn_.addListener(this, &RenderPanel::onPresetDramatic);
  guiPanel_.add(&presetDramaticBtn_);

  // Initialiser les valeurs depuis le ShaderManager
  updateUIFromShaderManager();

  ofLogNotice("RenderPanel") << "✅ Panel configured";
}

void RenderPanel::update() {
  // Rien de spécial à faire ici pour l'instant
}

void RenderPanel::draw() {
  if (!visible_)
    return;

  guiPanel_.draw();
}

// ========== CALLBACKS ==========

void RenderPanel::onReloadShaders() {
  if (ignoreFirstClickReload_) {
    ignoreFirstClickReload_ = false;
    return;
  }

  if (renderer_) {
    bool success = renderer_->getShaderManager().reload();
    if (success) {
      ofLogNotice("RenderPanel") << "✅ Shaders rechargés avec succès";
    } else {
      ofLogError("RenderPanel") << "❌ Échec du rechargement des shaders";
    }
  }
}

void RenderPanel::onLegacyMode() {
  if (ignoreFirstClickLegacy_) {
    ignoreFirstClickLegacy_ = false;
    return;
  }

  if (renderer_) {
    renderer_->getShaderManager().setLightingMode(render::LightingMode::LEGACY);
    render::g_useCustomShaders = false;  // Désactiver shaders custom
    renderer_->setLightingEnabled(true); // Activer l'éclairage
    ofLogNotice("RenderPanel") << "Mode: Legacy (ofLight)";
  }
}

void RenderPanel::onClassicMode() {
  if (ignoreFirstClickClassic_) {
    ignoreFirstClickClassic_ = false;
    return;
  }

  if (renderer_) {
    renderer_->getShaderManager().setLightingMode(render::LightingMode::CLASSIC);
    render::g_useCustomShaders = true;    // Activer shaders custom
    renderer_->setLightingEnabled(false); // Désactiver l'éclairage legacy
    applyUIToShaderManager();
    ofLogNotice("RenderPanel") << "Mode: Classic (Blinn-Phong)";
  }
}

void RenderPanel::onDebugMode() {
  if (ignoreFirstClickDebug_) {
    ignoreFirstClickDebug_ = false;
    return;
  }

  if (renderer_) {
    renderer_->getShaderManager().setLightingMode(render::LightingMode::NORMALS_DEBUG);
    render::g_useCustomShaders = true;    // Activer shaders custom
    renderer_->setLightingEnabled(false); // Désactiver l'éclairage legacy
    ofLogNotice("RenderPanel") << "Mode: Debug (Normales en couleurs)";
  }
}

void RenderPanel::onFlatMode() {
  if (ignoreFirstClickFlat_) {
    ignoreFirstClickFlat_ = false;
    return;
  }

  if (renderer_) {
    renderer_->getShaderManager().setLightingMode(render::LightingMode::FLAT);
    render::g_useCustomShaders = false;   // Pas de shaders
    renderer_->setLightingEnabled(false); // Désactiver l'éclairage legacy
    ofLogNotice("RenderPanel") << "Mode: Flat (sans éclairage)";
  }
}

void RenderPanel::onPresetDefault() {
  if (ignoreFirstClickPresetDefault_) {
    ignoreFirstClickPresetDefault_ = false;
    return;
  }

  if (renderer_) {
    auto config = render::ClassicLightingConfig::Default();
    renderer_->getShaderManager().setClassicConfig(config);
    updateUIFromShaderManager();
    ofLogNotice("RenderPanel") << "Preset: Default";
  }
}

void RenderPanel::onPresetSoft() {
  if (ignoreFirstClickPresetSoft_) {
    ignoreFirstClickPresetSoft_ = false;
    return;
  }

  if (renderer_) {
    auto config = render::ClassicLightingConfig::Soft();
    renderer_->getShaderManager().setClassicConfig(config);
    updateUIFromShaderManager();
    ofLogNotice("RenderPanel") << "Preset: Soft";
  }
}

void RenderPanel::onPresetDramatic() {
  if (ignoreFirstClickPresetDramatic_) {
    ignoreFirstClickPresetDramatic_ = false;
    return;
  }

  if (renderer_) {
    auto config = render::ClassicLightingConfig::Dramatic();
    renderer_->getShaderManager().setClassicConfig(config);
    updateUIFromShaderManager();
    ofLogNotice("RenderPanel") << "Preset: Dramatic";
  }
}

// ========== SYNCHRONISATION UI <-> SHADERS ==========

void RenderPanel::updateUIFromShaderManager() {
  if (!renderer_)
    return;

  const auto& config = renderer_->getShaderManager().getClassicConfig();

  // Mettre à jour les paramètres UI (sans déclencher les listeners)
  // lightDirParam_.setWithoutEventNotifications(config.lightDir);

  ofColor lightCol(config.lightColor.r * 255, config.lightColor.g * 255, config.lightColor.b * 255);
  lightColorParam_.setWithoutEventNotifications(lightCol);

  ofColor skyCol(config.skyColor.r * 255, config.skyColor.g * 255, config.skyColor.b * 255);
  skyColorParam_.setWithoutEventNotifications(skyCol);

  ofColor groundCol(config.groundColor.r * 255, config.groundColor.g * 255, config.groundColor.b * 255);
  groundColorParam_.setWithoutEventNotifications(groundCol);

  rimStrengthParam_.setWithoutEventNotifications(config.rimStrength);
}

void RenderPanel::applyUIToShaderManager() {
  if (!renderer_)
    return;

  auto& config = renderer_->getShaderManager().getClassicConfig();

  // Appliquer les valeurs UI au ShaderManager
  // config.lightDir = glm::normalize(lightDirParam_.get());

  auto lightCol = lightColorParam_.get();
  config.lightColor = glm::vec3(lightCol.r / 255.0f, lightCol.g / 255.0f, lightCol.b / 255.0f);

  auto skyCol = skyColorParam_.get();
  config.skyColor = glm::vec3(skyCol.r / 255.0f, skyCol.g / 255.0f, skyCol.b / 255.0f);

  auto groundCol = groundColorParam_.get();
  config.groundColor = glm::vec3(groundCol.r / 255.0f, groundCol.g / 255.0f, groundCol.b / 255.0f);

  config.rimStrength = rimStrengthParam_.get();
}

// ========== CALLBACKS PARAMÈTRES TEMPS RÉEL ==========

void RenderPanel::onLightDirChanged(glm::vec3& value) {
  applyUIToShaderManager();
}

void RenderPanel::onLightColorChanged(ofColor& value) {
  applyUIToShaderManager();
}

void RenderPanel::onSkyColorChanged(ofColor& value) {
  applyUIToShaderManager();
}

void RenderPanel::onGroundColorChanged(ofColor& value) {
  applyUIToShaderManager();
}

void RenderPanel::onRimStrengthChanged(float& value) {
  applyUIToShaderManager();
}

// ========== TONE MAPPING CALLBACKS ==========

void RenderPanel::onToneMappingToggle(bool& value) {
  if (renderer_) {
    renderer_->setToneMappingEnabled(value);
    ofLogNotice("RenderPanel") << "Tone Mapping: " << (value ? "ON" : "OFF");
  }
}

void RenderPanel::onToneMappingExposureChanged(float& value) {
  if (renderer_) {
    renderer_->setToneMappingExposure(value);
    ofLogVerbose("RenderPanel") << "Tone Mapping Exposure: " << value;
  }
}

} // namespace ui
