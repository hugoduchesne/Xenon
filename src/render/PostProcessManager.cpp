/**
 * @file PostProcessManager.cpp
 * @brief Implementation of post-processing effects
 */

#include "PostProcessManager.h"

#include <ofGraphics.h>
#include <ofLog.h>

namespace render {

bool PostProcessManager::setup(int width, int height) {
    width_ = width;
    height_ = height;
    
    // Allocate scene FBO
    sceneFbo_.allocate(createFboSettings(width, height));
    sceneFbo_.begin();
    ofClear(0, 0, 0, 255);
    sceneFbo_.end();
    
    // Load tone mapping shader
    bool shaderLoaded = toneMappingShader_.load("shaders/tonemap");
    if (!shaderLoaded) {
        ofLogError("PostProcessManager") << "Failed to load tone mapping shader";
        return false;
    }
    
    // Create fullscreen quad for post-processing
    createFullscreenQuad();
    
    ofLogNotice("PostProcessManager") << "Post-processing setup complete: " << width << "x" << height;
    return true;
}

void PostProcessManager::resize(int width, int height) {
    width_ = width;
    height_ = height;
    sceneFbo_.allocate(createFboSettings(width, height));
}

void PostProcessManager::begin() {
    if (!toneMappingEnabled_) {
        return;
    }
    
    sceneFbo_.begin();
}

void PostProcessManager::end() {
    if (!toneMappingEnabled_) {
        return;
    }
    
    sceneFbo_.end();
    applyToneMapping();
}

void PostProcessManager::applyToneMapping() {
    ofClear(0, 0, 0, 255);
    ofDisableDepthTest();
    ofDisableAlphaBlending();
    
    // Setup orthographic projection [-1, 1]
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    
    // Apply tone mapping shader
    toneMappingShader_.begin();
    toneMappingShader_.setUniformTexture("uSceneTexture", sceneFbo_.getTexture(), 0);
    toneMappingShader_.setUniform1f("uExposure", exposure_);
    
    fullscreenQuad_.draw();
    
    toneMappingShader_.end();
    
    // Restore OpenGL state
    ofEnableAlphaBlending();
    ofEnableDepthTest();
    
    // Restore fullscreen viewport
    glViewport(0, 0, width_, height_);
    glDisable(GL_SCISSOR_TEST);
}

ofFbo::Settings PostProcessManager::createFboSettings(int width, int height) {
    ofFbo::Settings settings;
    settings.width = width;
    settings.height = height;
    settings.internalformat = GL_RGBA16F; // HDR format
    settings.textureTarget = GL_TEXTURE_2D;
    settings.minFilter = GL_LINEAR;
    settings.wrapModeHorizontal = GL_CLAMP_TO_EDGE;
    settings.wrapModeVertical = GL_CLAMP_TO_EDGE;
    settings.useDepth = true;
    settings.useStencil = false;
    return settings;
}

void PostProcessManager::createFullscreenQuad() {
    // Y-inverted texture coordinates to compensate for FBO inversion
    fullscreenQuad_.setMode(OF_PRIMITIVE_TRIANGLE_STRIP);
    fullscreenQuad_.addVertex(glm::vec3(-1, -1, 0));
    fullscreenQuad_.addTexCoord(glm::vec2(0, 1));
    fullscreenQuad_.addVertex(glm::vec3(1, -1, 0));
    fullscreenQuad_.addTexCoord(glm::vec2(1, 1));
    fullscreenQuad_.addVertex(glm::vec3(-1, 1, 0));
    fullscreenQuad_.addTexCoord(glm::vec2(0, 0));
    fullscreenQuad_.addVertex(glm::vec3(1, 1, 0));
    fullscreenQuad_.addTexCoord(glm::vec2(1, 0));
}

} // namespace render
