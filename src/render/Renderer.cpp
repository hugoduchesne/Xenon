#include "Renderer.h"

#include "../primitives/utils/Camera.h"
#include "ofMain.h"
#include "scene/SceneManager.h"
#include "scene/SelectionManager.h"
#include "tools/ToolManager.h"
#include "ui/UIManager.h"

namespace render {

Renderer::Renderer() {}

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

void Renderer::renderViewport(const Viewport& viewport,
                              scene::SceneManager& scene,
                              scene::SelectionManager& selection,
                              tools::ToolManager& tools) {
  // 1. Configurer OpenGL pour ce viewport
  setupViewportGL(viewport);

  // 2. Commencer le rendu avec la caméra du viewport
  viewport.camera->begin(viewport.rect);

  // 3. Dessiner la scène
  if (viewport.showGrid) {
    drawGrid3D();
  }

  scene.draw();
  selection.draw3D(*viewport.camera);

  if (viewport.showGizmos) {
    tools.draw();
  }

  viewport.camera->end();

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

  // Dessiner la grille au sol (plan XY, Z=0)
  for (int i = 0; i <= divisions; i++) {
    float pos = -gridSize / 2 + i * step;

    // Lignes parallèles à X
    ofDrawLine(pos, -gridSize / 2, 0, pos, gridSize / 2, 0);

    // Lignes parallèles à Y
    ofDrawLine(-gridSize / 2, pos, 0, gridSize / 2, pos, 0);
  }

  // Axes principaux en couleur
  ofSetLineWidth(2);

  // Axe X (rouge)
  ofSetColor(255, 0, 0);
  ofDrawLine(-gridSize / 2, 0, 0, gridSize / 2, 0, 0);

  // Axe Y (vert)
  ofSetColor(0, 255, 0);
  ofDrawLine(0, -gridSize / 2, 0, 0, gridSize / 2, 0);

  // Axe Z (bleu)
  ofSetColor(0, 100, 255);
  ofDrawLine(0, 0, 0, 0, 0, 200);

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

} // namespace render
