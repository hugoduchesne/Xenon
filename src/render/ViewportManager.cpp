/**
 * @file ViewportManager.cpp
 * @brief Implémentation du gestionnaire de viewports
 * @date 2025-01-14
 */

#include "ViewportManager.h"

#include "../primitives/utils/Camera.h"
#include "ofLog.h"

namespace render {

bool Viewport::contains(float x, float y) const {
  return x >= rect.x && x <= rect.x + rect.width && y >= rect.y && y <= rect.y + rect.height;
}

void ViewportManager::setLayout(Layout layout,
                                int windowWidth,
                                int windowHeight,
                                const std::array<scene::Camera*, 4>& cameras) {
  layout_ = layout;
  windowWidth_ = windowWidth;
  windowHeight_ = windowHeight;
  cameras_ = cameras;

  // Recalculer les viewports selon le layout
  switch (layout_) {
  case Layout::Single:
    setupLayoutSingle(0);
    break;
  case Layout::Quad:
    setupLayoutQuad();
    break;
  case Layout::VerticalSplit:
    setupLayoutVerticalSplit();
    break;
  case Layout::HorizontalSplit:
    setupLayoutHorizontalSplit();
    break;
  }

  ofLogNotice("ViewportManager") << "Layout changé vers " << static_cast<int>(layout_);
}

void ViewportManager::resize(int windowWidth, int windowHeight) {
  windowWidth_ = windowWidth;
  windowHeight_ = windowHeight;

  // Recalculer avec le même layout
  setLayout(layout_, windowWidth_, windowHeight_, cameras_);
}

Viewport* ViewportManager::getViewportAt(float x, float y) {
  // Convertir coordonnées souris (Y=0 en haut) en coordonnées OpenGL (Y=0 en bas)
  float yOpenGL = windowHeight_ - y;

  for (auto& viewport : viewports_) {
    if (viewport.contains(x, yOpenGL)) {
      return &viewport;
    }
  }
  return nullptr;
}

void ViewportManager::setActiveViewport(int index) {
  // Désactiver tous
  for (auto& vp : viewports_) {
    vp.isActive = false;
  }

  // Activer celui demandé
  if (index >= 0 && index < static_cast<int>(viewports_.size())) {
    viewports_[index].isActive = true;
  }
}

void ViewportManager::setupLayoutQuad() {
  viewports_.clear();
  viewports_.resize(4);

  int halfW = windowWidth_ / 2;
  int halfH = windowHeight_ / 2;

  // OpenGL Y=0 est EN BAS de l'écran, mais on veut afficher logiquement :
  // TOP-LEFT (écran) = Y élevé (OpenGL Y=halfH à windowHeight)
  // BOTTOM-LEFT (écran) = Y bas (OpenGL Y=0 à halfH)

  // Top-left : Perspective (coordonnées OpenGL : Y=halfH, écran : en haut à gauche)
  viewports_[0].rect = ofRectangle(0, halfH, halfW, halfH);
  viewports_[0].camera = cameras_[0];
  viewports_[0].showGrid = true;
  viewports_[0].showGizmos = true;

  // Top-right : Top view (coordonnées OpenGL : Y=halfH, écran : en haut à droite)
  viewports_[1].rect = ofRectangle(halfW, halfH, halfW, halfH);
  viewports_[1].camera = cameras_[1];
  viewports_[1].showGrid = true;
  viewports_[1].showGizmos = true;

  // Bottom-left : Front view (coordonnées OpenGL : Y=0, écran : en bas à gauche)
  viewports_[2].rect = ofRectangle(0, 0, halfW, halfH);
  viewports_[2].camera = cameras_[2];
  viewports_[2].showGrid = true;
  viewports_[2].showGizmos = true;

  // Bottom-right : Right view (coordonnées OpenGL : Y=0, écran : en bas à droite)
  viewports_[3].rect = ofRectangle(halfW, 0, halfW, halfH);
  viewports_[3].camera = cameras_[3];
  viewports_[3].showGrid = true;
  viewports_[3].showGizmos = true;

  ofLogNotice("ViewportManager") << "Layout Quad: 4 vues de " << halfW << "x" << halfH;
}

void ViewportManager::setupLayoutSingle(int cameraIndex) {
  viewports_.clear();
  viewports_.resize(1);

  viewports_[0].rect = ofRectangle(0, 0, windowWidth_, windowHeight_);
  viewports_[0].camera = cameras_[cameraIndex];
  viewports_[0].showGrid = true;
  viewports_[0].showGizmos = true;
  viewports_[0].isActive = true;

  ofLogNotice("ViewportManager") << "Layout Single: 1 vue " << windowWidth_ << "x" << windowHeight_;
}

void ViewportManager::setupLayoutVerticalSplit() {
  viewports_.clear();
  viewports_.resize(2);

  int halfW = windowWidth_ / 2;

  // Gauche : Perspective
  viewports_[0].rect = ofRectangle(0, 0, halfW, windowHeight_);
  viewports_[0].camera = cameras_[0];
  viewports_[0].showGrid = true;
  viewports_[0].showGizmos = true;

  // Droite : Top view
  viewports_[1].rect = ofRectangle(halfW, 0, halfW, windowHeight_);
  viewports_[1].camera = cameras_[1];
  viewports_[1].showGrid = true;
  viewports_[1].showGizmos = true;

  ofLogNotice("ViewportManager") << "Layout Vertical Split: 2 vues de " << halfW << "x" << windowHeight_;
}

void ViewportManager::setupLayoutHorizontalSplit() {
  viewports_.clear();
  viewports_.resize(2);

  int halfH = windowHeight_ / 2;

  // Haut : Perspective (coordonnées souris : Y=0 en haut, mais glViewport : Y=halfH en bas)
  viewports_[0].rect = ofRectangle(0, halfH, windowWidth_, halfH);
  viewports_[0].camera = cameras_[0];
  viewports_[0].showGrid = true;
  viewports_[0].showGizmos = true;

  // Bas : Front view (coordonnées souris : Y=halfH, glViewport : Y=0)
  viewports_[1].rect = ofRectangle(0, 0, windowWidth_, halfH);
  viewports_[1].camera = cameras_[2];
  viewports_[1].showGrid = true;
  viewports_[1].showGizmos = true;

  ofLogNotice("ViewportManager") << "Layout Horizontal Split: 2 vues de " << windowWidth_ << "x" << halfH;
}

} // namespace render
