/**
 * @file Renderer.h
 * @brief Main rendering orchestrator (refactored to use subsystems)
 */

#pragma once

#include "ShaderManager.h"
#include "ViewportManager.h"
#include "GridRenderer.h"
#include "DebugRenderer.h"
#include "LightingSystem.h"
#include "PostProcessManager.h"
#include "RenderContext.h"

#include <array>
#include <string>

// Forward declarations
namespace scene {
class SceneManager;
class SelectionManager;
class Camera;
} // namespace scene

namespace tools {
class ToolManager;
}

namespace ui {
class UIManager;
}

namespace render {

// ✅ NOUVEAU : Contexte de rendu global accessible par les objets
// NOTE: Utiliser un pointeur global n'est pas idéal architecturalement,
// mais c'est la solution la plus simple et performante pour éviter
// de passer le contexte à travers toute la hiérarchie de draw()
extern ShaderManager* g_activeShader; // nullptr = pas de shader actif

/**
 * @class Renderer
 * @brief Orchestrates rendering of the complete application
 * 
 * @details REFACTORED to follow SOLID principles:
 * - Single Responsibility: Orchestration only, delegates to subsystems
 * - Open/Closed: Easy to extend with new subsystems
 * - Dependency Inversion: Depends on abstractions (interfaces)
 * 
 * Responsibilities:
 * - Coordinate viewport rendering
 * - Manage rendering subsystems (lighting, post-processing, debug)
 * - Provide high-level rendering API
 * 
 * @note Global variables removed - state passed via RenderContext
 */
class Renderer {
public:
    Renderer();
    
    /**
     * @brief Initialize renderer with cameras
     * @param cameras Array of 4 cameras (Persp, Top, Front, Right)
     * @param windowWidth Initial window width
     * @param windowHeight Initial window height
     */
    void setup(const std::array<scene::Camera*, 4>& cameras, int windowWidth, int windowHeight);
    
    /**
     * @brief Handle window resize
     */
    void resize(int width, int height);
    
    /**
     * @brief Set viewport layout
     */
    void setLayout(ViewportManager::Layout layout);
    
    /**
     * @brief Main render function with multi-viewports
     */
    void render(
        scene::SceneManager& scene,
        scene::SelectionManager& selection,
        tools::ToolManager& tools,
        ui::UIManager& ui,
        const ofColor& bgColor
    );
    
    /**
     * @brief Render scene for export (no UI, no debug)
     */
    void renderSceneForExport(scene::SceneManager& scene, int cameraIndex, const ofColor& bgColor);
    
    // Subsystem access
    ViewportManager& getViewportManager() { return viewportManager_; }
    ShaderManager& getShaderManager() { return shaderManager_; }
    LightingSystem& getLightingSystem() { return lightingSystem_; }
    PostProcessManager& getPostProcessManager() { return postProcessManager_; }
    GridRenderer& getGridRenderer() { return gridRenderer_; }
    DebugRenderer& getDebugRenderer() { return debugRenderer_; }
    
    // Configuration
    void setLightingEnabled(bool enabled) { lightingEnabled_ = enabled; }
    bool isLightingEnabled() const { return lightingEnabled_; }
    
private:
    // Window state
    std::array<scene::Camera*, 4> cameras_;
    int windowWidth_;
    int windowHeight_;
    
    // Subsystems (COMPOSITION pattern - delegates responsibilities)
    ViewportManager viewportManager_;
    ShaderManager shaderManager_;
    LightingSystem lightingSystem_;
    PostProcessManager postProcessManager_;
    GridRenderer gridRenderer_;
    DebugRenderer debugRenderer_;
    
    // Configuration
    bool lightingEnabled_ = true;
    bool useCustomShaders_ = true;
    
    // Rendering pipeline methods
    void renderViewport(
        const Viewport& viewport,
        scene::SceneManager& scene,
        scene::SelectionManager& selection,
        tools::ToolManager& tools
    );
    
    void setupViewportGL(const Viewport& viewport);
    void drawViewportBorder(const Viewport& viewport);
    void renderUI(ui::UIManager& ui);
    
    RenderContext createRenderContext(const Viewport& viewport);
};

} // namespace render
