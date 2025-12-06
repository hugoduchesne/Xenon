#include "Rectangle2D.h"

#include "ofGraphics.h"
#include "render/Renderer.h" // Pour g_activeShader

namespace scene {

Rectangle2D::Rectangle2D(float width, float height, const std::string& name)
    : Object2D(name), width_(width), height_(height) {}

void Rectangle2D::update(float deltaTime) {
  // Rien à mettre à jour pour un rectangle statique
}

void Rectangle2D::draw() const {
  if (!visible_)
    return;

  ofPushMatrix();
  ofPushStyle();

  // Appliquer la transformation 3D (position, rotation, scale)
  applyTransform3D();

  // Dessiner le rectangle centré
  drawRectangle();

  ofPopStyle();
  ofPopMatrix();
}

// Helper : dessiner le rectangle fill + stroke
void Rectangle2D::drawRectangle() const {
  float x = -width_ / 2.0f;
  float y = -height_ / 2.0f;

  // Mode texture : dessiner avec UV mapping plan
  if (hasTexture() && texture_ && texture_->isAllocated()) {
    ofSetColor(255, 255, 255, 255); // Blanc pour ne pas teinter

    // Dessiner la texture directement avec ofTexture::draw()
    texture_->getOFTexture().draw(x, y, width_, height_);

    // Dessiner le stroke par-dessus
    if (strokeWidth_ > 0) {
      ofSetColor(strokeColor_);
      ofSetLineWidth(strokeWidth_);
      ofNoFill();
      ofDrawRectangle(x, y, width_, height_);
    }
  }
  // Mode couleur (classique)
  else {
    if (filled_) {
      ofSetColor(fillColor_);
      ofFill();
      ofDrawRectangle(x, y, width_, height_);
    }

    ofSetColor(strokeColor_);
    ofSetLineWidth(strokeWidth_);
    ofNoFill();
    ofDrawRectangle(x, y, width_, height_);
  }
}

scene::Bounds2D Rectangle2D::boundsLocal2D() const {
  return scene::Bounds2D::fromCenterSize(glm::vec2(0, 0), glm::vec2(width_, height_));
}

} // namespace scene
