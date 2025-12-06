/**
 * @file LightingSystem.h
 * @brief Manages 3-point lighting setup
 */

#pragma once

#include <ofLight.h>

namespace render {

/**
 * @brief 3-point lighting system (key, fill, rim)
 * @details Extracted from Renderer to follow Single Responsibility Principle
 * @note Currently uses legacy ofLight system (will be replaced in future refactoring)
 */
class LightingSystem {
public:
    LightingSystem();
    
    /**
     * @brief Setup the 3-point lighting configuration
     */
    void setup();
    
    /**
     * @brief Enable all lights
     */
    void enableLights();
    
    /**
     * @brief Disable all lights
     */
    void disableLights();
    
    /**
     * @brief Check if lighting is currently active
     */
    bool isLightingActive() const { return lightingActive_; }
    
    /**
     * @brief Set lighting active state
     */
    void setLightingActive(bool active) { lightingActive_ = active; }
    
private:
    ofLight keyLight_;   // Main light
    ofLight fillLight_;  // Fill light
    ofLight rimLight_;   // Rim/back light
    bool lightingActive_ = false;
    
    void setupKeyLight();
    void setupFillLight();
    void setupRimLight();
};

} // namespace render
