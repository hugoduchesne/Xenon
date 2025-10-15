#include "Polygon2D.h"

#include "ofGraphics.h"
#include "ofPath.h"

#include <cmath>

namespace scene {

Polygon2D::Polygon2D(int numSides, float radius, const std::string& name)
    : Object2D(name), numSides_(numSides), radius_(radius) {}

void Polygon2D::update(float deltaTime) {
  // Rien à mettre à jour
}

void Polygon2D::draw() const {
  if (!visible_)
    return;

  ofPushMatrix();
  ofPushStyle();

  applyTransform3D();
  drawPolygon();

  ofPopStyle();
  ofPopMatrix();
}

// Helper : dessiner le polygone via ofPath
void Polygon2D::drawPolygon() const {
  ofPath path;
  path.setCircleResolution(numSides_);

  // Calculer les points du polygone
  for (int i = 0; i < numSides_; ++i) {
    float angle = (i * 2.0f * M_PI / numSides_) - M_PI / 2.0f; // Commence en haut
    float x = radius_ * cos(angle);
    float y = radius_ * sin(angle);

    if (i == 0) {
      path.moveTo(x, y);
    } else {
      path.lineTo(x, y);
    }
  }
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

scene::Bounds2D Polygon2D::boundsLocal2D() const {
  return scene::Bounds2D::fromCenterSize(glm::vec2(0, 0), glm::vec2(radius_ * 2, radius_ * 2));
}

scene::Bounds2D Polygon2D::boundsWorld2D() const {
  // Échantillonner tous les points du polygone
  glm::mat4 matrix = getTransformMatrix();

  scene::Bounds2D worldBounds;

  for (int i = 0; i < numSides_; ++i) {
    float angle = (i * 2.0f * M_PI / numSides_) - M_PI / 2.0f;

    // Point sur le contour du polygone dans l'espace local (sans scale manuel)
    glm::vec2 localPoint(radius_ * cos(angle), radius_ * sin(angle));

    // Transformer en espace monde (la matrice contient déjà le scale)
    glm::vec4 worldPoint = matrix * glm::vec4(localPoint.x, localPoint.y, 0.0f, 1.0f);
    worldBounds.expandToInclude(glm::vec2(worldPoint.x, worldPoint.y));
  }

  return worldBounds;
}

} // namespace scene
