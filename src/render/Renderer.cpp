#include "Renderer.h"

#include "../primitives/utils/Camera.h"
#include "ofMain.h"
#include "scene/SceneManager.h"
#include "scene/SelectionManager.h"
#include "tools/ToolManager.h"
#include "ui/UIManager.h"

namespace render {

// Variable globale pour l'état d'éclairage pendant le rendu
bool g_lightingActive = false;

Renderer::Renderer() {
  setupLighting();
}

void Renderer::setup(const std::array<scene::Camera*, 4>& cameras, int windowWidth, int windowHeight) {
  cameras_ = cameras;
  windowWidth_ = windowWidth;
  windowHeight_ = windowHeight;

  // Initialiser en mode Quad par défaut
  viewportManager_.setLayout(ViewportManager::Layout::Quad, windowWidth_, windowHeight_, cameras_);

  ofLogNotice("Renderer") << "Renderer setup: " << windowWidth_ << "x" << windowHeight_;
}

void Renderer::resize(int width, int height) {
  windowWidth_ = width;
  windowHeight_ = height;
  viewportManager_.resize(width, height);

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
  // Fond uniforme
  ofBackground(bgColor);

  // Rendre chaque viewport actif
  for (const auto& viewport : viewportManager_.getViewports()) {
    renderViewport(viewport, scene, selection, tools);
  }

  // Réinitialiser les matrices pour l'UI (projection 2D orthographique)
  // ofSetupScreen() configure la projection 2D adaptée à la fenêtre
  ofSetupScreen();

  // UI par-dessus tous les viewports
  renderUI(ui);

  // Debug info (en utilisant la première caméra pour l'info)
  if (!viewportManager_.getViewports().empty()) {
    const auto& firstViewport = viewportManager_.getViewports()[0];
    drawDebugInfo(tools.getActiveToolName(),
                  selection.getSelectionCount(),
                  scene.getObjects().size(),
                  firstViewport.camera->getPosition3D());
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

  // Activer l'éclairage pour la perspective
  bool useLighting = lightingEnabled_ && (camera->getType() == scene::CameraType::PERSPECTIVE);
  g_lightingActive = useLighting;

  if (useLighting) {
    ofEnableLighting();
    keyLight_.enable();
    fillLight_.enable();
    rimLight_.enable();
  }

  // Dessiner grille + scène (toujours avec grille pour l'export)
  drawGrid3D();
  scene.draw();

  // Désactiver l'éclairage
  if (useLighting) {
    keyLight_.disable();
    fillLight_.disable();
    rimLight_.disable();
    ofDisableLighting();
  }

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

  // ========== ÉCLAIRAGE CONDITIONNEL PAR TYPE DE CAMÉRA ==========
  // Perspective = avec éclairage (beau, réaliste)
  // Orthographiques (Top/Front/Right) = sans éclairage (flat, technique, plus rapide)
  bool useLighting = lightingEnabled_ && (viewport.camera->getType() == scene::CameraType::PERSPECTIVE);

  // Mettre à jour la variable globale pour que les primitives sachent quoi faire
  g_lightingActive = useLighting;

  if (useLighting) {
    ofEnableLighting();
    keyLight_.enable();
    fillLight_.enable();
    rimLight_.enable();
  }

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

  // 5. Désactiver l'éclairage (si on l'avait activé)
  if (useLighting) {
    keyLight_.disable();
    fillLight_.disable();
    rimLight_.disable();
    ofDisableLighting();
  }

  // 4. Désactiver scissor test
  glDisable(GL_SCISSOR_TEST);

  // 5. Dessiner bordure si viewport actif
  if (viewport.isActive) {
    drawViewportBorder(viewport);
  }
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

  ofSetColor(255, 150, 0); // Orange pour viewport actif
  ofSetLineWidth(3);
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

  ofLogNotice("Renderer") << "Lighting configured: 3-point lighting (key + fill + rim)";
}

} // namespace render
