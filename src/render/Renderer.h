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
#include "SkyboxRenderer.h"
#include "Cubemap.h"
#include "RenderContext.h"

#include <array>
#include <memory>
#include <string>
#include <vector>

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
    SkyboxRenderer& getSkyboxRenderer() { return skyboxRenderer_; }
    
    // Skybox management
    bool loadSkybox(const std::string& right, const std::string& left,
                    const std::string& top, const std::string& bottom,
                    const std::string& front, const std::string& back);
    
    /**
     * @brief Load cubemap from 6 separate files into a specific slot
     * @param index Cubemap slot (0 or 1)
     */
    bool loadCubemap(const std::string& right, const std::string& left,
                     const std::string& top, const std::string& bottom,
                     const std::string& front, const std::string& back,
                     int index);
    
    /**
     * @brief Load skybox from a single atlas image
     * @param path Path to cubemap atlas (PNG/JPG with 6 faces in horizontal cross layout)
     * @return true if loading successful
     */
    bool loadSkyboxFromAtlas(const std::string& path);
    
    /**
     * @brief Load a second cubemap from atlas (for dual environment mapping)
     * @param path Path to second cubemap atlas
     * @param index Cubemap slot index (0 or 1)
     * @return true if loading successful
     */
    bool loadCubemapFromAtlas(const std::string& path, int index = 0);
    
    /**
     * @brief Switch active cubemap for skybox and reflections
     * @param index Cubemap index (0 or 1)
     */
    void setActiveCubemap(int index);
    
    /**
     * @brief Get number of loaded cubemaps
     */
    int getCubemapCount() const { return cubemaps_.size(); }
    
    bool hasSkybox() const { return skyboxRenderer_.isReady(); }
    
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
    SkyboxRenderer skyboxRenderer_;
    std::shared_ptr<Cubemap> cubemap_;
    
    // ✅ Support for multiple cubemaps
    std::vector<std::shared_ptr<Cubemap>> cubemaps_;
    int activeCubemapIndex_ = 0;
    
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
