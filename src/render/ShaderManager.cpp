#include "ShaderManager.h"

#include "ofLog.h"

#include <glm/gtc/type_ptr.hpp>

namespace render {

ShaderManager::ShaderManager() {
  // Configuration par défaut
  classicConfig_ = ClassicLightingConfig::Default();
}

bool ShaderManager::setup() {
  ofLogNotice("ShaderManager") << "Initializing shader system...";

  // Charger le shader Classic
  if (!loadClassicShader()) {
    ofLogWarning("ShaderManager") << "⚠️ Custom shaders not found, falling back to Legacy mode";
    ofLogWarning("ShaderManager") << "   (Create bin/data/shaders/classic.vert and classic.frag for custom shaders)";
    currentMode_ = LightingMode::LEGACY;
    return true; // Return true to allow Legacy mode
  }

  // Charger le shader Debug
  if (!loadDebugShader()) {
    ofLogWarning("ShaderManager") << "⚠️ Failed to load Debug shader (non-critical)";
  }

  // Mode par défaut : Classic
  currentMode_ = LightingMode::CLASSIC;

  ofLogNotice("ShaderManager") << "✅ Shader system initialized (mode: Classic)";
  return true;
}

bool ShaderManager::loadClassicShader() {
  // ✅ CORRECTION : ofShader::load() cherche automatiquement dans bin/data/
  // Il faut donc donner juste le nom sans l'extension (OF va chercher .vert et .frag)
  bool success = classicShader_.load("shaders/classic");

  if (success) {
    ofLogNotice("ShaderManager") << "✅ Classic shader loaded (Blinn-Phong)";
  } else {
    ofLogError("ShaderManager") << "❌ Failed to load Classic shader";
    ofLogError("ShaderManager") << "   Expected files: bin/data/shaders/classic.vert and classic.frag";
  }

  return success;
}

bool ShaderManager::loadDebugShader() {
  bool success = debugShader_.load("shaders/debug");

  if (success) {
    ofLogNotice("ShaderManager") << "✅ Debug shader loaded (normales en couleurs)";
  } else {
    ofLogError("ShaderManager") << "❌ Failed to load Debug shader";
    ofLogError("ShaderManager") << "   Expected files: bin/data/shaders/debug.vert and debug.frag";
  }

  return success;
}

void ShaderManager::setLightingMode(LightingMode mode) {
  // Validation selon les modes disponibles
  switch (mode) {
  case LightingMode::LEGACY:
  case LightingMode::CLASSIC:
  case LightingMode::NORMALS_DEBUG:
  case LightingMode::FLAT:
    currentMode_ = mode;
    ofLogNotice("ShaderManager") << "Lighting mode changed: " << getLightingModeName(mode);
    break;

  case LightingMode::MATCAP:
  case LightingMode::PBR_LIGHT:
    ofLogWarning("ShaderManager") << "Mode " << getLightingModeName(mode)
                                  << " not implemented yet. Staying in current mode.";
    break;

  default:
    ofLogError("ShaderManager") << "Unknown lighting mode";
    break;
  }
}

bool ShaderManager::usesShader() const {
  return currentMode_ == LightingMode::CLASSIC || currentMode_ == LightingMode::NORMALS_DEBUG
         || currentMode_ == LightingMode::MATCAP || currentMode_ == LightingMode::PBR_LIGHT;
}

void ShaderManager::begin(const glm::mat4& modelMatrix,
                          const glm::mat4& viewMatrix,
                          const glm::mat4& projectionMatrix,
                          const glm::vec3& cameraPos) {
  if (!usesShader()) {
    return; // Pas de shader pour Legacy/Flat
  }

  // DEBUG: Log la première fois
  static bool firstCall = true;
  if (firstCall) {
    ofLogNotice("ShaderManager") << "✅ begin() appelé pour mode: " << getLightingModeName(currentMode_);
    firstCall = false;
  }

  switch (currentMode_) {
  case LightingMode::CLASSIC:
    if (!classicShader_.isLoaded()) {
      ofLogError("ShaderManager") << "❌ ERREUR: Classic shader pas chargé!";
      return;
    }
    classicShader_.begin();
    setupClassicUniforms(modelMatrix, viewMatrix, projectionMatrix, cameraPos);
    break;

  case LightingMode::NORMALS_DEBUG:
    if (!debugShader_.isLoaded()) {
      ofLogError("ShaderManager") << "❌ ERREUR: Debug shader pas chargé!";
      return;
    }
    debugShader_.begin();
    // Pas besoin d'uniformes custom pour le debug shader
    break;

    // case LightingMode::MATCAP:
    //   matCapShader_.begin();
    //   break;

  default:
    break;
  }
}

void ShaderManager::end() {
  if (!usesShader()) {
    return;
  }

  switch (currentMode_) {
  case LightingMode::CLASSIC:
    classicShader_.end();
    break;

  case LightingMode::NORMALS_DEBUG:
    debugShader_.end();
    break;

    // case LightingMode::MATCAP:
    //   matCapShader_.end();
    //   break;

  default:
    break;
  }
}

void ShaderManager::setupClassicUniforms(const glm::mat4& modelMatrix,
                                         const glm::mat4& viewMatrix,
                                         const glm::mat4& projectionMatrix,
                                         const glm::vec3& cameraPos) {
  // NOTE: Les matrices modelViewMatrix, projectionMatrix, modelViewProjectionMatrix
  // sont automatiquement gérées par openFrameworks quand le shader est actif.
  // On n'a besoin d'envoyer que nos uniformes custom.

  // Lumière (hardcodée en view space dans le shader)
  classicShader_.setUniform3f("uLightColor", classicConfig_.lightColor);

  // Ambiante hémisphérique
  classicShader_.setUniform3f("uSkyColor", classicConfig_.skyColor);
  classicShader_.setUniform3f("uGroundColor", classicConfig_.groundColor);

  // Matériau par défaut (peut être overridé ensuite)
  classicShader_.setUniform3f("uBaseColor", classicConfig_.baseColor);
  classicShader_.setUniform1f("uSpecular", classicConfig_.specular);
  classicShader_.setUniform1f("uShininess", classicConfig_.shininess);
  classicShader_.setUniform1f("uRimStrength", classicConfig_.rimStrength);
  
  // ✅ Camera position for reflections (world space)
  classicShader_.setUniform3f("uCameraPos", cameraPos);
  
  // ✅ Default reflectivity (will be overridden per-object)
  classicShader_.setUniform1f("uReflectivity", 0.0f);
}

void ShaderManager::setMaterialUniforms(const glm::vec3& baseColor, float specular, float shininess) {
  if (!usesShader()) {
    return;
  }

  switch (currentMode_) {
  case LightingMode::CLASSIC:
    classicShader_.setUniform3f("uBaseColor", baseColor);
    classicShader_.setUniform1f("uSpecular", specular);
    classicShader_.setUniform1f("uShininess", shininess);
    break;

  default:
    break;
  }
}

void ShaderManager::setReflectionUniforms(float reflectivity) {
  if (!usesShader()) {
    return;
  }

  switch (currentMode_) {
  case LightingMode::CLASSIC:
    classicShader_.setUniform1f("uReflectivity", reflectivity);
    
    // Bind environment cubemap to texture unit 1
    if (environmentCubemapID_ != 0) {
      glActiveTexture(GL_TEXTURE1);
      glBindTexture(GL_TEXTURE_CUBE_MAP, environmentCubemapID_);
      classicShader_.setUniform1i("uEnvironmentMap", 1); // Texture unit 1
      glActiveTexture(GL_TEXTURE0); // Reset to default
    }
    break;

  default:
    break;
  }
}

bool ShaderManager::reload() {
  ofLogNotice("ShaderManager") << "Reloading shaders...";

  bool success = true;

  // Recharger le shader actif
  if (currentMode_ == LightingMode::CLASSIC) {
    success &= loadClassicShader();
  } else if (currentMode_ == LightingMode::NORMALS_DEBUG) {
    success &= loadDebugShader();
  }

  if (success) {
    ofLogNotice("ShaderManager") << "✅ Shaders reloaded successfully";
  } else {
    ofLogError("ShaderManager") << "❌ Failed to reload some shaders";
  }

  return success;
}

} // namespace render
