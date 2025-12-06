/**
 * @file RenderContext.h
 * @brief Shared rendering state (replaces global variables)
 */

#pragma once

#include <glm/glm.hpp>
#include <ofRectangle.h>

// Forward declarations
namespace render {
class ShaderManager;
}

namespace render {

/**
 * @brief Rendering context passed to subsystems
 * @details Replaces global variables with clean state object
 * @note Follows Dependency Inversion Principle
 */
struct RenderContext {
    // Camera state
    glm::mat4 viewMatrix;
    glm::mat4 projectionMatrix;
    glm::vec3 cameraPosition;
    
    // Rendering state
    ShaderManager* shaderManager = nullptr;
    bool lightingEnabled = false;
    bool useCustomShaders = true;
    
    // Viewport
    ofRectangle viewport;
};

} // namespace render
