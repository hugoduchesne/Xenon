#include "Triangle2D.h"

#include "ofGraphics.h"
#include "ofPath.h"

#include <cmath>

namespace scene {

Triangle2D::Triangle2D(float size, const std::string& name) : Object2D(name), size_(size) {}

void Triangle2D::update(float deltaTime) {
  // Rien à mettre à jour
}

void Triangle2D::draw() const {
  if (!visible_)
    return;

  ofPushMatrix();
  ofPushStyle();

  applyTransform3D();
  drawTriangle();

  ofPopStyle();
  ofPopMatrix();
}

// Helper : dessiner le triangle équilatéral via ofPath
void Triangle2D::drawTriangle() const {
  float halfSize = size_ / 2.0f;
  float height = size_ * 0.866f; // sqrt(3)/2

  ofPath path;
  path.moveTo(0, -height / 2.0f);        // Sommet haut
  path.lineTo(-halfSize, height / 2.0f); // Coin bas gauche
  path.lineTo(halfSize, height / 2.0f);  // Coin bas droit
  path.close();

  if (filled_) {
    path.setFillColor(fillColor_);
    path.setFilled(true);
  } else {
    path.setFilled(false);
  }

  path.setStrokeColor(strokeColor_);
  path.setStrokeWidth(strokeWidth_);
  path.draw();
}

scene::Bounds2D Triangle2D::boundsLocal2D() const {
  float height = size_ * 0.866f;
  return scene::Bounds2D::fromCenterSize(glm::vec2(0, 0), glm::vec2(size_, height));
}

scene::Bounds2D Triangle2D::boundsWorld2D() const {
  // Transformer les 3 coins du triangle
  glm::mat4 matrix = getTransformMatrix();

  scene::Bounds2D worldBounds;

  float halfSize = size_ / 2.0f;
  float height = size_ * 0.866f;

  // Les 3 sommets du triangle (sans scale manuel)
  glm::vec2 vertices[3] = {
      glm::vec2(0, -height / 2.0f), glm::vec2(-halfSize, height / 2.0f), glm::vec2(halfSize, height / 2.0f)};

  for (int i = 0; i < 3; ++i) {
    // Transformer en espace monde (la matrice contient déjà le scale)
    glm::vec4 worldPoint = matrix * glm::vec4(vertices[i].x, vertices[i].y, 0.0f, 1.0f);
    worldBounds.expandToInclude(glm::vec2(worldPoint.x, worldPoint.y));
  }

  return worldBounds;
}

} // namespace scene
