/**
 * @file PostProcessManager.h
 * @brief Manages post-processing effects (tone mapping, etc.)
 */

#pragma once

#include <ofFbo.h>
#include <ofMesh.h>
#include <ofShader.h>

namespace render {

/**
 * @brief Post-processing manager (tone mapping)
 * @details Extracted from Renderer to follow Single Responsibility Principle
 */
class PostProcessManager {
public:
    PostProcessManager() = default;
    
    /**
     * @brief Setup post-processing system
     * @param width Window width
     * @param height Window height
     * @return true if setup successful
     */
    bool setup(int width, int height);
    
    /**
     * @brief Resize FBOs to new dimensions
     */
    void resize(int width, int height);
    
    /**
     * @brief Begin rendering to scene FBO
     */
    void begin();
    
    /**
     * @brief End rendering and apply post-processing
     */
    void end();
    
    /**
     * @brief Get the scene FBO for reading
     */
    const ofFbo& getSceneFbo() const { return sceneFbo_; }
    
    // Configuration
    void setToneMappingEnabled(bool enabled) { toneMappingEnabled_ = enabled; }
    bool isToneMappingEnabled() const { return toneMappingEnabled_; }
    
    void setExposure(float exposure) { exposure_ = exposure; }
    float getExposure() const { return exposure_; }
    
private:
    ofFbo sceneFbo_;
    ofShader toneMappingShader_;
    ofMesh fullscreenQuad_;
    
    bool toneMappingEnabled_ = false;
    float exposure_ = 1.0f;
    
    int width_ = 0;
    int height_ = 0;
    
    void applyToneMapping();
    ofFbo::Settings createFboSettings(int width, int height);
    void createFullscreenQuad();
};

} // namespace render
