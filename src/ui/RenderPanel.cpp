/**
 * @file RenderPanel.cpp
 * @brief Implementation of RenderPanel (REFACTORED)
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

  lightColorParam_.set("Light Color", ofColor(255, 255, 255));
  guiPanel_.add(lightColorParam_);

  skyColorParam_.set("Sky", ofColor(153, 166, 191));
  guiPanel_.add(skyColorParam_);

  groundColorParam_.set("Ground", ofColor(38, 38, 51));
  guiPanel_.add(groundColorParam_);

  rimStrengthParam_.set("Rim Light", 0.15f, 0.0f, 0.5f);
  guiPanel_.add(rimStrengthParam_);

  // Listeners for real-time shader updates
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

  // ========== CUBEMAP / SKYBOX ==========
  cubemapLabel_.setup("— Cubemap / Skybox —", "");
  guiPanel_.add(&cubemapLabel_);

  cubemapIndexParam_.set("Active Cubemap", 0, 0, 1);
  guiPanel_.add(cubemapIndexParam_);

  switchCubemapBtn_.setup("🔄 Switch Cubemap");
  switchCubemapBtn_.addListener(this, &RenderPanel::onSwitchCubemap);
  guiPanel_.add(&switchCubemapBtn_);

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

  // Initialize values from ShaderManager
  updateUIFromShaderManager();

  ofLogNotice("RenderPanel") << "✅ Panel configured";
}

void RenderPanel::update() {
  // Nothing special to do here for now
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
      ofLogNotice("RenderPanel") << "✅ Shaders reloaded successfully";
    } else {
      ofLogError("RenderPanel") << "❌ Failed to reload shaders";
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
    renderer_->getShaderManager().reload(); // ✅ Force reload after mode change
    renderer_->setLightingEnabled(true); // Enable legacy lighting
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
    renderer_->getShaderManager().reload(); // ✅ Force reload after mode change
    renderer_->setLightingEnabled(true); // ✅ Enable lighting (not disable!)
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
    renderer_->getShaderManager().reload(); // ✅ Force reload after mode change
    renderer_->setLightingEnabled(true); // ✅ Enable lighting (not disable!)
    ofLogNotice("RenderPanel") << "Mode: Debug (Normals in colors)";
  }
}

void RenderPanel::onFlatMode() {
  if (ignoreFirstClickFlat_) {
    ignoreFirstClickFlat_ = false;
    return;
  }

  if (renderer_) {
    renderer_->getShaderManager().setLightingMode(render::LightingMode::FLAT);
    renderer_->getShaderManager().reload(); // ✅ Force reload after mode change
    renderer_->setLightingEnabled(true); // ✅ Enable lighting (not disable!)
    ofLogNotice("RenderPanel") << "Mode: Flat (no lighting)";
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

void RenderPanel::onSwitchCubemap() {
  if (ignoreFirstClickSwitchCubemap_) {
    ignoreFirstClickSwitchCubemap_ = false;
    return;
  }

  if (renderer_) {
    int currentIndex = cubemapIndexParam_.get();
    int nextIndex = (currentIndex + 1) % 2;  // Toggle between 0 and 1
    
    renderer_->setActiveCubemap(nextIndex);
    cubemapIndexParam_.setWithoutEventNotifications(nextIndex);
    
    ofLogNotice("RenderPanel") << "✅ Switched to cubemap " << nextIndex;
  }
}

// ========== UI <-> SHADER SYNCHRONIZATION ==========

void RenderPanel::updateUIFromShaderManager() {
  if (!renderer_)
    return;

  const auto& config = renderer_->getShaderManager().getClassicConfig();

  // Update UI parameters (without triggering listeners)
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

  // Apply UI values to ShaderManager
  auto lightCol = lightColorParam_.get();
  config.lightColor = glm::vec3(lightCol.r / 255.0f, lightCol.g / 255.0f, lightCol.b / 255.0f);

  auto skyCol = skyColorParam_.get();
  config.skyColor = glm::vec3(skyCol.r / 255.0f, skyCol.g / 255.0f, skyCol.b / 255.0f);

  auto groundCol = groundColorParam_.get();
  config.groundColor = glm::vec3(groundCol.r / 255.0f, groundCol.g / 255.0f, groundCol.b / 255.0f);

  config.rimStrength = rimStrengthParam_.get();
}

// ========== REAL-TIME PARAMETER CALLBACKS ==========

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
    renderer_->getPostProcessManager().setToneMappingEnabled(value);
    ofLogNotice("RenderPanel") << "Tone Mapping: " << (value ? "ON" : "OFF");
  }
}

void RenderPanel::onToneMappingExposureChanged(float& value) {
  if (renderer_) {
    renderer_->getPostProcessManager().setExposure(value);
    ofLogVerbose("RenderPanel") << "Tone Mapping Exposure: " << value;
  }
}

} // namespace ui
