#include "Renderer.h"

#include "../primitives/utils/Camera.h"
#include "ofMain.h"
#include "scene/SceneManager.h"
#include "scene/SelectionManager.h"
#include "tools/ToolManager.h"
#include "ui/UIManager.h"

namespace render {

// ========== CONTEXTE DE RENDU GLOBAL ==========
bool g_lightingActive = false;
bool g_useCustomShaders = true;
ShaderManager* g_activeShaderManager = nullptr;
glm::mat4 g_activeViewMatrix;
glm::mat4 g_activeProjectionMatrix;
glm::vec3 g_activeCameraPosition;

Renderer::Renderer() {
  setupLighting();

  // Initialiser le système de shaders
  if (!shaderManager_.setup()) {
    ofLogError("Renderer") << "Failed to initialize shader system, falling back to Legacy mode";
    shaderManager_.setLightingMode(LightingMode::LEGACY);
    g_useCustomShaders = false;
  }
}

void Renderer::setup(const std::array<scene::Camera*, 4>& cameras, int windowWidth, int windowHeight) {
  cameras_ = cameras;
  windowWidth_ = windowWidth;
  windowHeight_ = windowHeight;

  // Initialiser en mode Quad par défaut
  viewportManager_.setLayout(ViewportManager::Layout::Quad, windowWidth_, windowHeight_, cameras_);

  // === POST-PROCESSING: Tone Mapping ===
  // 1. Initialiser le FBO pour capturer le rendu (format HDR)
  ofFbo::Settings fboSettings;
  fboSettings.width = windowWidth;
  fboSettings.height = windowHeight;
  fboSettings.internalformat = GL_RGBA16F; // 16-bit float pour HDR
  fboSettings.textureTarget = GL_TEXTURE_2D;
  fboSettings.minFilter = GL_LINEAR;
  fboSettings.wrapModeHorizontal = GL_CLAMP_TO_EDGE;
  fboSettings.wrapModeVertical = GL_CLAMP_TO_EDGE;
  fboSettings.useDepth = true;
  fboSettings.useStencil = false;
  
  sceneFbo_.allocate(fboSettings);
  sceneFbo_.begin();
  ofClear(0, 0, 0, 255);
  sceneFbo_.end();

  // 2. Charger le shader de tone mapping
  bool shaderLoaded = toneMappingShader_.load("shaders/tonemap");
  if (!shaderLoaded) {
    ofLogError("Renderer") << "❌ Failed to load tone mapping shader";
  } else {
    ofLogNotice("Renderer") << "✅ Tone mapping shader loaded";
  }

  // 3. Créer un mesh fullscreen pour le post-process
  // ⚠️ IMPORTANT: Le quad doit être dessiné À L'ENVERS en Y pour compenser l'inversion du FBO
  fullscreenQuad_.setMode(OF_PRIMITIVE_TRIANGLE_STRIP);
  fullscreenQuad_.addVertex(glm::vec3(-1, -1, 0));  // Bottom-left
  fullscreenQuad_.addTexCoord(glm::vec2(0, 1));      // Y inversé pour FBO
  fullscreenQuad_.addVertex(glm::vec3(1, -1, 0));   // Bottom-right
  fullscreenQuad_.addTexCoord(glm::vec2(1, 1));      // Y inversé pour FBO
  fullscreenQuad_.addVertex(glm::vec3(-1, 1, 0));   // Top-left
  fullscreenQuad_.addTexCoord(glm::vec2(0, 0));      // Y inversé pour FBO
  fullscreenQuad_.addVertex(glm::vec3(1, 1, 0));    // Top-right
  fullscreenQuad_.addTexCoord(glm::vec2(1, 0));      // Y inversé pour FBO

  ofLogNotice("Renderer") << "Renderer setup: " << windowWidth_ << "x" << windowHeight_;
}

void Renderer::resize(int width, int height) {
  windowWidth_ = width;
  windowHeight_ = height;
  viewportManager_.resize(width, height);

  // Réallouer le FBO à la nouvelle taille
  ofFbo::Settings fboSettings;
  fboSettings.width = width;
  fboSettings.height = height;
  fboSettings.internalformat = GL_RGBA16F;
  fboSettings.textureTarget = GL_TEXTURE_2D;
  fboSettings.minFilter = GL_LINEAR;
  fboSettings.wrapModeHorizontal = GL_CLAMP_TO_EDGE;
  fboSettings.wrapModeVertical = GL_CLAMP_TO_EDGE;
  fboSettings.useDepth = true;
  fboSettings.useStencil = false;
  
  sceneFbo_.allocate(fboSettings);

  ofLogNotice("Renderer") << "Renderer resized: " << width << "x" << height;
}

void Renderer::setLayout(ViewportManager::Layout layout) {
  viewportManager_.setLayout(layout, windowWidth_, windowHeight_, cameras_);
}

void Renderer::render(scene::SceneManager& scene,
                      scene::SelectionManager& selection,
                      tools::ToolManager& tools,
                      ui::UIManager& ui,
                      const ofColor& bgColor) {
  // Si tone mapping activé, rendre dans le FBO
  if (toneMappingEnabled_) {
    sceneFbo_.begin();
    ofClear(bgColor);

    // ⚠️ FIX: Inverser Y des viewports pour compenser l'inversion du FBO
    // Le FBO a Y=0 en bas, mais la texture résultante a Y=0 en haut
    auto viewports = viewportManager_.getViewports();
    for (auto& viewport : viewports) {
      // Inverser Y : ce qui était en haut va en bas et vice-versa
      float newY = windowHeight_ - viewport.rect.y - viewport.rect.height;
      viewport.rect.y = newY;
    }

    // Rendre chaque viewport avec Y inversé
    for (const auto& viewport : viewports) {
      renderViewport(viewport, scene, selection, tools);
    }

    sceneFbo_.end();

    // Appliquer le tone mapping sur le FBO
    ofClear(0, 0, 0, 255);
    ofDisableDepthTest();
    ofDisableAlphaBlending();
    
    // Configurer une projection orthographique [-1,1]
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    
    // Activer le shader et lier la texture
    toneMappingShader_.begin();
    toneMappingShader_.setUniformTexture("uSceneTexture", sceneFbo_.getTexture(), 0);
    toneMappingShader_.setUniform1f("uExposure", toneMappingExposure_);
    
    // Dessiner le quad fullscreen
    fullscreenQuad_.draw();
    
    toneMappingShader_.end();
    
    // Réactiver les états OpenGL
    ofEnableAlphaBlending();
    ofEnableDepthTest();

    // ⚠️ CRITICAL FIX: Restaurer le viewport fullscreen après tone mapping
    // Sans ça, le viewport reste configuré sur le dernier viewport rendu
    glViewport(0, 0, windowWidth_, windowHeight_);
    glDisable(GL_SCISSOR_TEST);
  } else {
    // Rendu normal sans tone mapping
    ofBackground(bgColor);
    
    // Rendre chaque viewport actif
    for (const auto& viewport : viewportManager_.getViewports()) {
      renderViewport(viewport, scene, selection, tools);
    }
  }

  // Réinitialiser les matrices pour l'UI (projection 2D orthographique)
  ofSetupScreen();

  // UI par-dessus tous les viewports
  renderUI(ui);

  // Debug info (en utilisant la première caméra pour l'info)
  if (!viewportManager_.getViewports().empty()) {
    const auto& firstViewport = viewportManager_.getViewports()[0];
    drawDebugInfo(tools.getActiveToolName(),
                  selection.getSelectionCount(),
                  scene.getObjects().size(),
                  firstViewport.camera->getGlobalPosition());
  }
}

void Renderer::renderSceneForExport(scene::SceneManager& scene, int cameraIndex, const ofColor& bgColor) {
  // Fond
  ofClear(bgColor);

  // Vérifier index caméra
  if (cameraIndex < 0 || cameraIndex >= static_cast<int>(cameras_.size()) || !cameras_[cameraIndex]) {
    ofLogError("Renderer") << "❌ Index caméra invalide pour export: " << cameraIndex;
    return;
  }

  scene::Camera* camera = cameras_[cameraIndex];

  // Commencer le rendu avec la caméra
  ofRectangle fullRect(0, 0, ofGetWidth(), ofGetHeight());
  camera->begin(fullRect);

  // ========== MISE À JOUR DU CONTEXTE DE RENDU GLOBAL ==========
  g_activeShaderManager = &shaderManager_;
  g_activeViewMatrix = camera->getModelViewMatrix();
  float aspectRatio = static_cast<float>(ofGetWidth()) / static_cast<float>(ofGetHeight());
  g_activeProjectionMatrix = camera->getProjectionMatrix(aspectRatio);
  g_activeCameraPosition = camera->getGlobalPosition();

  // Activer l'éclairage pour la perspective
  bool useLighting = lightingEnabled_ && (camera->getType() == scene::CameraType::PERSPECTIVE);

  // ========== SYSTÈME D'ÉCLAIRAGE : CUSTOM SHADERS vs LEGACY ==========
  // IMPORTANT: g_lightingActive doit être vrai UNIQUEMENT pour le mode Legacy (ofLight)
  // Sinon les primitives appliquent ofMaterial en plus du shader custom !
  if (useLighting && !g_useCustomShaders) {
    // Mode LEGACY (ofLight + ofMaterial - ancien système)
    g_lightingActive = true;
    ofEnableLighting();
    keyLight_.enable();
    fillLight_.enable();
    rimLight_.enable();
  } else {
    // Mode Custom Shaders ou Flat : pas de ofLight/ofMaterial
    g_lightingActive = false;
  }
  // Note: Les shaders custom fonctionnent de manière indépendante via g_useCustomShaders

  // Dessiner grille + scène (toujours avec grille pour l'export)
  drawGrid3D();
  scene.draw();

  // Désactiver l'éclairage SYSTÉMATIQUEMENT
  keyLight_.disable();
  fillLight_.disable();
  rimLight_.disable();
  ofDisableLighting();

  camera->end();
}

void Renderer::renderViewport(const Viewport& viewport,
                              scene::SceneManager& scene,
                              scene::SelectionManager& selection,
                              tools::ToolManager& tools) {
  // 1. Configurer OpenGL pour ce viewport
  setupViewportGL(viewport);

  // 2. Commencer le rendu avec la caméra du viewport
  viewport.camera->begin(viewport.rect);

  // ========== MISE À JOUR DU CONTEXTE DE RENDU GLOBAL ==========
  g_activeShaderManager = &shaderManager_;
  g_activeViewMatrix = viewport.camera->getModelViewMatrix();
  float aspectRatio = viewport.rect.width / viewport.rect.height;
  g_activeProjectionMatrix = viewport.camera->getProjectionMatrix(aspectRatio);
  g_activeCameraPosition = viewport.camera->getGlobalPosition();

  // ========== ÉCLAIRAGE CONDITIONNEL PAR TYPE DE CAMÉRA ==========
  // Perspective = avec éclairage (beau, réaliste)
  // Orthographiques (Top/Front/Right) = sans éclairage (flat, technique, plus rapide)
  bool useLighting = lightingEnabled_ && (viewport.camera->getType() == scene::CameraType::PERSPECTIVE);

  // ========== SYSTÈME D'ÉCLAIRAGE : CUSTOM SHADERS vs LEGACY ==========
  // IMPORTANT: g_lightingActive doit être vrai UNIQUEMENT pour le mode Legacy (ofLight)
  // Sinon les primitives appliquent ofMaterial en plus du shader custom !
  if (useLighting && !g_useCustomShaders) {
    // Mode LEGACY (ofLight + ofMaterial - ancien système)
    g_lightingActive = true;
    ofEnableLighting();
    keyLight_.enable();
    fillLight_.enable();
    rimLight_.enable();
  } else {
    // Mode Custom Shaders ou Flat : pas de ofLight/ofMaterial
    g_lightingActive = false;
  }
  // Note: Les shaders custom fonctionnent de manière indépendante via g_useCustomShaders

  // 4. Dessiner la scène complète
  if (viewport.showGrid) {
    drawGrid3D();
  }

  scene.draw();
  selection.draw3D(*viewport.camera);

  if (viewport.showGizmos) {
    tools.draw();
  }

  viewport.camera->end();

  // 5. Désactiver l'éclairage SYSTÉMATIQUEMENT (même si on ne l'a pas activé)
  // Pour garantir qu'aucune lumière ne persiste entre les frames
  keyLight_.disable();
  fillLight_.disable();
  rimLight_.disable();
  ofDisableLighting();

  // 6. Désactiver scissor test
  glDisable(GL_SCISSOR_TEST);

  // 5. Dessiner bordure pour tous les viewports
  drawViewportBorder(viewport);
}

void Renderer::setupViewportGL(const Viewport& viewport) {
  // Configurer le viewport OpenGL (zone de rendu)
  glViewport(viewport.rect.x, viewport.rect.y, viewport.rect.width, viewport.rect.height);

  // Configurer scissor test (clipping)
  glScissor(viewport.rect.x, viewport.rect.y, viewport.rect.width, viewport.rect.height);
  glEnable(GL_SCISSOR_TEST);
}

void Renderer::drawViewportBorder(const Viewport& viewport) {
  ofPushStyle();
  glDisable(GL_DEPTH_TEST);

  // ✅ Couleur différente selon si le viewport est actif ou non
  if (viewport.isActive) {
    ofSetColor(255, 150, 0); // Orange pour viewport actif
    ofSetLineWidth(3);
  } else {
    ofSetColor(80, 80, 80); // Gris foncé pour viewports inactifs
    ofSetLineWidth(1);
  }
  ofNoFill();

  ofDrawRectangle(viewport.rect);

  // Nom de la caméra en haut à gauche du viewport
  ofSetColor(255);
  ofDrawBitmapString(viewport.camera->getName(), viewport.rect.x + 10, viewport.rect.y + 20);

  glEnable(GL_DEPTH_TEST);
  ofPopStyle();
}

void Renderer::renderScene3D(ofCamera* camera,
                             scene::SceneManager& scene,
                             scene::SelectionManager& selection,
                             tools::ToolManager& tools) {
  camera->begin();

  drawGrid3D();
  scene.draw();
  selection.draw3D(*camera);
  tools.draw();

  camera->end();
}

void Renderer::renderUI(ui::UIManager& ui) {
  ofDisableDepthTest();
  ui.draw();
  ofEnableDepthTest();
}

void Renderer::drawGrid3D() {
  ofPushStyle();
  ofSetColor(80, 80, 80); // Gris foncé
  ofSetLineWidth(1);

  float gridSize = 2000.0f;
  int divisions = 40;
  float step = gridSize / divisions;

  // Dessiner la grille au sol (plan XZ, Y=0) - CORRECT pour Y-up
  for (int i = 0; i <= divisions; i++) {
    float pos = -gridSize / 2 + i * step;

    // Lignes parallèles à X (gauche-droite)
    ofDrawLine(pos, 0, -gridSize / 2, pos, 0, gridSize / 2);

    // Lignes parallèles à Z (avant-arrière)
    ofDrawLine(-gridSize / 2, 0, pos, gridSize / 2, 0, pos);
  }

  // Axes principaux en couleur
  ofSetLineWidth(2);

  // Axe X (rouge) - Gauche/Droite
  ofSetColor(255, 0, 0);
  ofDrawLine(-gridSize / 2, 0, 0, gridSize / 2, 0, 0);

  // Axe Y (vert) - Haut/Bas (vertical)
  ofSetColor(0, 255, 0);
  ofDrawLine(0, 0, 0, 0, 400, 0);

  // Axe Z (bleu) - Avant/Arrière
  ofSetColor(0, 100, 255);
  ofDrawLine(0, 0, -gridSize / 2, 0, 0, gridSize / 2);

  ofPopStyle();
}

void Renderer::drawDebugInfo(const std::string& toolName,
                             int selectionCount,
                             int objectCount,
                             const glm::vec3& camPos) {
  ofPushStyle();
  ofSetColor(255);

  // Ligne 1 : Infos système
  std::string info = "Tool: " + toolName;
  info += " | Selection: " + std::to_string(selectionCount);
  info += " | Objects: " + std::to_string(objectCount);
  info += " | Camera: (" + ofToString(camPos.x, 0) + ", " + ofToString(camPos.y, 0) + ", "
          + ofToString(camPos.z, 0) + ")";
  ofDrawBitmapString(info, 10, ofGetHeight() - 40);

  // Ligne 2 : Aide raccourcis
  ofDrawBitmapString(
      "[S] Select | [W] Move | [E] Rotate | [R] Scale | [Delete] Delete | [Right-Click] Camera",
      10,
      ofGetHeight() - 20);

  ofPopStyle();
}

void Renderer::setupLighting() {
  // Configuration 3-point lighting classique (key, fill, rim)

  // ========== KEY LIGHT (Lumière principale) ==========
  // Positionnée en haut à droite de la scène, devant
  // Lumière directionnelle blanche, intensité forte
  keyLight_.setDirectional();
  keyLight_.setPosition(500, 800, 500); // Haut-droite-devant
  keyLight_.lookAt(glm::vec3(0, 0, 0));
  keyLight_.setDiffuseColor(ofColor(255, 255, 255));  // Blanc pur
  keyLight_.setSpecularColor(ofColor(255, 255, 255)); // Reflets blancs
  keyLight_.setAmbientColor(ofColor(50, 50, 50));     // Lumière ambiante douce

  // ========== FILL LIGHT (Lumière de remplissage) ==========
  // Positionnée à gauche, plus douce, pour adoucir les ombres
  // Lumière directionnelle, intensité moyenne
  fillLight_.setDirectional();
  fillLight_.setPosition(-400, 300, 300); // Gauche-devant
  fillLight_.lookAt(glm::vec3(0, 0, 0));
  fillLight_.setDiffuseColor(ofColor(150, 150, 180));  // Bleu doux (simule ciel)
  fillLight_.setSpecularColor(ofColor(100, 100, 100)); // Reflets doux

  // ========== RIM LIGHT (Lumière de contour) ==========
  // Positionnée derrière, pour créer un halo/contour
  // Lumière directionnelle, intensité moyenne
  rimLight_.setDirectional();
  rimLight_.setPosition(0, 400, -600); // Derrière-haut
  rimLight_.lookAt(glm::vec3(0, 0, 0));
  rimLight_.setDiffuseColor(ofColor(200, 200, 220));  // Blanc-bleu léger
  rimLight_.setSpecularColor(ofColor(150, 150, 150)); // Reflets moyens

  // IMPORTANT: Désactiver explicitement toutes les lumières au démarrage !
  // Elles ne seront activées que quand on passe en mode Legacy
  keyLight_.disable();
  fillLight_.disable();
  rimLight_.disable();
  ofDisableLighting();

  ofLogNotice("Renderer") << "Lighting configured: 3-point lighting (key + fill + rim)";
}

} // namespace render
