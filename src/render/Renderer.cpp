/**
 * @file Renderer.cpp
 * @brief Implementation of main rendering orchestrator (REFACTORED)
 */

#include "Renderer.h"

#include "../primitives/utils/Camera.h"
#include "ofMain.h"
#include "scene/SceneManager.h"
#include "scene/SelectionManager.h"
#include "tools/ToolManager.h"
#include "ui/UIManager.h"

#include <chrono> // Pour profiling

namespace render {

// ✅ NOUVEAU : Définition du contexte global
ShaderManager* g_activeShader = nullptr;

Renderer::Renderer() {
    // Subsystems self-initialize
    lightingSystem_.setup();
}

void Renderer::setup(const std::array<scene::Camera*, 4>& cameras, int windowWidth, int windowHeight) {
    cameras_ = cameras;
    windowWidth_ = windowWidth;
    windowHeight_ = windowHeight;
    
    // Setup viewport manager
    viewportManager_.setLayout(ViewportManager::Layout::Quad, windowWidth_, windowHeight_, cameras_);
    
    // ✅ Réactiver les shaders custom avec rendu séparé 2D/3D
    if (!shaderManager_.setup()) {
        ofLogWarning("Renderer") << "Custom shaders not found, falling back to no lighting";
        useCustomShaders_ = false;
    } else {
        useCustomShaders_ = true;
        ofLogNotice("Renderer") << "✅ Custom shaders loaded successfully";
        ofLogNotice("Renderer") << "   Using two-pass rendering (3D with shader, 2D without)";
    }
    
    // Setup post-processing
    if (!postProcessManager_.setup(windowWidth, windowHeight)) {
        ofLogWarning("Renderer") << "Post-processing disabled due to setup failure";
    }
    
    ofLogNotice("Renderer") << "Renderer setup: " << windowWidth_ << "x" << windowHeight_;
    ofLogNotice("Renderer") << "  Lighting mode: " << (useCustomShaders_ ? "Custom Shaders (Two-Pass)" : "No Lighting");
}

void Renderer::resize(int width, int height) {
    windowWidth_ = width;
    windowHeight_ = height;
    viewportManager_.resize(width, height);
    postProcessManager_.resize(width, height);
    
    ofLogNotice("Renderer") << "Renderer resized: " << width << "x" << height;
}

void Renderer::setLayout(ViewportManager::Layout layout) {
    viewportManager_.setLayout(layout, windowWidth_, windowHeight_, cameras_);
}

void Renderer::render(
    scene::SceneManager& scene,
    scene::SelectionManager& selection,
    tools::ToolManager& tools,
    ui::UIManager& ui,
    const ofColor& bgColor
) {
    // Post-processing enabled: render to FBO
    if (postProcessManager_.isToneMappingEnabled()) {
        postProcessManager_.begin();
        ofClear(bgColor);
        
        // Fix viewport Y-inversion for FBO rendering
        auto viewports = viewportManager_.getViewports();
        for (auto& viewport : viewports) {
            float newY = windowHeight_ - viewport.rect.y - viewport.rect.height;
            viewport.rect.y = newY;
        }
        
        for (const auto& viewport : viewports) {
            renderViewport(viewport, scene, selection, tools);
        }
        
        postProcessManager_.end();
    }
    // Normal rendering: direct to screen
    else {
        ofBackground(bgColor);
        
        for (const auto& viewport : viewportManager_.getViewports()) {
            renderViewport(viewport, scene, selection, tools);
        }
    }
    
    // Reset matrices for UI rendering
    ofSetupScreen();
    
    // Render UI overlay
    renderUI(ui);
    
    // Draw debug info
    if (!viewportManager_.getViewports().empty()) {
        const auto& firstViewport = viewportManager_.getViewports()[0];
        debugRenderer_.drawInfo(
            tools.getActiveToolName(),
            selection.getSelectionCount(),
            scene.getObjects().size(),
            firstViewport.camera->getGlobalPosition()
        );
    }
}

void Renderer::renderSceneForExport(scene::SceneManager& scene, int cameraIndex, const ofColor& bgColor) {
    ofClear(bgColor);
    
    // Validate camera index
    if (cameraIndex < 0 || cameraIndex >= static_cast<int>(cameras_.size()) || !cameras_[cameraIndex]) {
        ofLogError("Renderer") << "Invalid camera index for export: " << cameraIndex;
        return;
    }
    
    scene::Camera* camera = cameras_[cameraIndex];
    ofRectangle fullRect(0, 0, ofGetWidth(), ofGetHeight());
    
    // Begin camera rendering
    camera->begin(fullRect);
    
    // Determine if lighting should be enabled
    bool useLighting = lightingEnabled_ && (camera->getType() == scene::CameraType::PERSPECTIVE);
    
    // Activer l'éclairage selon le mode
    if (useLighting && !useCustomShaders_) {
        lightingSystem_.setLightingActive(true);
        lightingSystem_.enableLights();
    } else {
        lightingSystem_.setLightingActive(false);
    }
    
    // Render scene with grid
    gridRenderer_.draw();
    scene.draw();
    
    // Désactiver l'éclairage
    if (useLighting && !useCustomShaders_) {
        lightingSystem_.disableLights();
    }
    
    camera->end();
}

void Renderer::renderViewport(
    const Viewport& viewport,
    scene::SceneManager& scene,
    scene::SelectionManager& selection,
    tools::ToolManager& tools
) {
    // Setup OpenGL state for viewport
    setupViewportGL(viewport);
    
    // Begin camera rendering
    viewport.camera->begin(viewport.rect);
    
    // ✅ Clear depth buffer at the start of each viewport
    glClear(GL_DEPTH_BUFFER_BIT);
    
    // ✅ MULTI-PASS RENDERING STRATEGY:
    // Pass 0: Skybox (if available)
    // Pass 1: Grid (no shader)
    // Pass 2: 3D objects (with shader if enabled)
    // Pass 3: 2D objects (no shader)
    // Pass 4: Selection + Tools (no shader)
    
    bool useLighting = lightingEnabled_ && (viewport.camera->getType() == scene::CameraType::PERSPECTIVE);
    bool useShader = useLighting && useCustomShaders_ && shaderManager_.usesShader();
    
    // === PASS 0: Skybox (background, before everything) ===
    if (skyboxRenderer_.isReady() && viewport.camera->getType() == scene::CameraType::PERSPECTIVE) {
        glm::mat4 viewMatrix = viewport.camera->getModelViewMatrix();
        glm::mat4 projectionMatrix = viewport.camera->getProjectionMatrix(
            viewport.rect.width / viewport.rect.height
        );
        skyboxRenderer_.draw(viewMatrix, projectionMatrix);
    }
    
    // === PASS 1: Grid (no shader) ===
    if (viewport.showGrid) {
        g_activeShader = nullptr;
        gridRenderer_.draw();
    }
    
    // === PASS 2: 3D objects (with shader) ===
    if (useShader) {
        glm::mat4 viewMatrix = viewport.camera->getModelViewMatrix();
        glm::mat4 projectionMatrix = viewport.camera->getProjectionMatrix(
            viewport.rect.width / viewport.rect.height
        );
        glm::vec3 cameraPos = viewport.camera->getGlobalPosition();
        glm::mat4 identityMatrix(1.0f);
        
        // ✅ Pass environment cubemap to shader for reflections
        if (cubemap_ && cubemap_->isAllocated()) {
            shaderManager_.setEnvironmentCubemap(cubemap_->getTextureID());
        }
        
        shaderManager_.begin(identityMatrix, viewMatrix, projectionMatrix, cameraPos);
        g_activeShader = &shaderManager_;
        
        // Draw only 3D objects
        scene.draw3D();
        
        shaderManager_.end();
        g_activeShader = nullptr;
    } else {
        // No shader: draw 3D objects with flat colors
        g_activeShader = nullptr;
        scene.draw3D();
    }
    
    // === PASS 3: 2D objects (no shader) ===
    g_activeShader = nullptr;
    scene.draw2D();
    
    // === PASS 4: Selection + Tools (no shader) ===
    selection.draw3D(*viewport.camera);
    
    if (viewport.showGizmos) {
        tools.draw();
    }
    
    viewport.camera->end();
    
    // Disable scissor test
    glDisable(GL_SCISSOR_TEST);
    
    // Draw viewport border
    drawViewportBorder(viewport);
}

void Renderer::setupViewportGL(const Viewport& viewport) {
    // Configure OpenGL viewport
    glViewport(viewport.rect.x, viewport.rect.y, viewport.rect.width, viewport.rect.height);
    
    // Configure scissor test (clipping)
    glScissor(viewport.rect.x, viewport.rect.y, viewport.rect.width, viewport.rect.height);
    glEnable(GL_SCISSOR_TEST);
}

void Renderer::drawViewportBorder(const Viewport& viewport) {
    ofPushStyle();
    glDisable(GL_DEPTH_TEST);
    
    // Active viewport: orange border
    if (viewport.isActive) {
        ofSetColor(255, 150, 0);
        ofSetLineWidth(3);
    }
    // Inactive viewport: dark gray border
    else {
        ofSetColor(80, 80, 80);
        ofSetLineWidth(1);
    }
    
    ofNoFill();
    ofDrawRectangle(viewport.rect);
    
    // Draw camera name
    ofSetColor(255);
    ofDrawBitmapString(viewport.camera->getName(), viewport.rect.x + 10, viewport.rect.y + 20);
    
    glEnable(GL_DEPTH_TEST);
    ofPopStyle();
}

void Renderer::renderUI(ui::UIManager& ui) {
    ofDisableDepthTest();
    ui.draw();
    ofEnableDepthTest();
}

RenderContext Renderer::createRenderContext(const Viewport& viewport) {
    RenderContext context;
    context.viewMatrix = viewport.camera->getModelViewMatrix();
    context.projectionMatrix = viewport.camera->getProjectionMatrix(
        viewport.rect.width / viewport.rect.height
    );
    context.cameraPosition = viewport.camera->getGlobalPosition();
    context.shaderManager = &shaderManager_;
    context.lightingEnabled = lightingEnabled_;
    context.useCustomShaders = useCustomShaders_;
    context.viewport = viewport.rect;
    return context;
}

bool Renderer::loadSkybox(const std::string& right, const std::string& left,
                          const std::string& top, const std::string& bottom,
                          const std::string& front, const std::string& back) {
    // Create cubemap
    cubemap_ = std::make_shared<Cubemap>();
    
    if (!cubemap_->loadFromFiles(right, left, top, bottom, front, back)) {
        ofLogError("Renderer") << "Failed to load skybox cubemap";
        cubemap_ = nullptr;
        return false;
    }
    
    // Setup skybox renderer
    if (!skyboxRenderer_.setup(cubemap_)) {
        ofLogError("Renderer") << "Failed to setup skybox renderer";
        cubemap_ = nullptr;
        return false;
    }
    
    ofLogNotice("Renderer") << "✅ Skybox loaded successfully";
    return true;
}

bool Renderer::loadCubemap(const std::string& right, const std::string& left,
                           const std::string& top, const std::string& bottom,
                           const std::string& front, const std::string& back,
                           int index) {
    // Create cubemap
    auto cubemap = std::make_shared<Cubemap>();
    
    if (!cubemap->loadFromFiles(right, left, top, bottom, front, back)) {
        ofLogError("Renderer") << "Failed to load cubemap from 6 files";
        return false;
    }
    
    // Add to cubemaps vector
    if (index >= static_cast<int>(cubemaps_.size())) {
        cubemaps_.resize(index + 1);
    }
    cubemaps_[index] = cubemap;
    
    // If this is the first cubemap, set it as active and setup skybox
    if (index == 0 || !skyboxRenderer_.isReady()) {
        cubemap_ = cubemap;
        activeCubemapIndex_ = index;
        
        if (!skyboxRenderer_.setup(cubemap)) {
            ofLogError("Renderer") << "Failed to setup skybox renderer";
            return false;
        }
    }
    
    ofLogNotice("Renderer") << "✅ Cubemap " << index << " loaded from 6 files";
    return true;
}

bool Renderer::loadSkyboxFromAtlas(const std::string& path) {
    // Create cubemap
    cubemap_ = std::make_shared<Cubemap>();
    
    if (!cubemap_->loadFromAtlas(path, "horizontal")) {
        ofLogError("Renderer") << "Failed to load skybox from atlas: " << path;
        cubemap_ = nullptr;
        return false;
    }
    
    // Setup skybox renderer
    if (!skyboxRenderer_.setup(cubemap_)) {
        ofLogError("Renderer") << "Failed to setup skybox renderer";
        cubemap_ = nullptr;
        return false;
    }
    
    ofLogNotice("Renderer") << "✅ Skybox loaded from atlas: " << path;
    return true;
}

bool Renderer::loadCubemapFromAtlas(const std::string& path, int index) {
    // Create cubemap
    auto cubemap = std::make_shared<Cubemap>();
    
    if (!cubemap->loadFromAtlas(path, "horizontal")) {
        ofLogError("Renderer") << "Failed to load cubemap from atlas: " << path;
        return false;
    }
    
    // Add to cubemaps vector
    if (index >= static_cast<int>(cubemaps_.size())) {
        cubemaps_.resize(index + 1);
    }
    cubemaps_[index] = cubemap;
    
    // If this is the first cubemap, set it as active and setup skybox
    if (index == 0 || !skyboxRenderer_.isReady()) {
        cubemap_ = cubemap;
        activeCubemapIndex_ = index;
        
        if (!skyboxRenderer_.setup(cubemap)) {
            ofLogError("Renderer") << "Failed to setup skybox renderer";
            return false;
        }
    }
    
    ofLogNotice("Renderer") << "✅ Cubemap " << index << " loaded from atlas: " << path;
    return true;
}

void Renderer::setActiveCubemap(int index) {
    if (index < 0 || index >= static_cast<int>(cubemaps_.size())) {
        ofLogWarning("Renderer") << "Invalid cubemap index: " << index;
        return;
    }
    
    if (!cubemaps_[index] || !cubemaps_[index]->isAllocated()) {
        ofLogWarning("Renderer") << "Cubemap " << index << " not loaded";
        return;
    }
    
    activeCubemapIndex_ = index;
    cubemap_ = cubemaps_[index];
    
    // Update skybox renderer with new cubemap
    skyboxRenderer_.setup(cubemap_);
    
    ofLogNotice("Renderer") << "✅ Switched to cubemap " << index;
}

} // namespace render
