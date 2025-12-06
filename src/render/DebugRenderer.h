/**
 * @file DebugRenderer.h
 * @brief Renders debug information overlay
 */

#pragma once

#include <glm/glm.hpp>
#include <string>

namespace render {

/**
 * @brief Renders debug information (tool, selection, FPS, etc.)
 * @details Extracted from Renderer to follow Single Responsibility Principle
 */
class DebugRenderer {
public:
    DebugRenderer() = default;
    
    /**
     * @brief Draw debug info at bottom of screen
     * @param toolName Active tool name
     * @param selectionCount Number of selected objects
     * @param objectCount Total number of objects in scene
     * @param cameraPos Camera position
     */
    void drawInfo(
        const std::string& toolName,
        int selectionCount,
        int objectCount,
        const glm::vec3& cameraPos
    );
    
    void setVisible(bool visible) { visible_ = visible; }
    bool isVisible() const { return visible_; }
    
private:
    bool visible_ = true;
};

} // namespace render
