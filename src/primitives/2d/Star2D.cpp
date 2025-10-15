#include "Star2D.h"

#include "ofGraphics.h"
#include "ofPath.h"

#include <cmath>

namespace scene {

Star2D::Star2D(int numBranches, float outerRadius, float innerRadius, const std::string& name)
    : Object2D(name), numBranches_(numBranches), outerRadius_(outerRadius), innerRadius_(innerRadius) {}

void Star2D::update(float deltaTime) {
  // Rien à mettre à jour
}

void Star2D::draw() const {
  if (!visible_)
    return;

  ofPushMatrix();
  ofPushStyle();

  applyTransform3D();
  drawStar();

  ofPopStyle();
  ofPopMatrix();
}

// Helper : dessiner l'étoile via ofPath
void Star2D::drawStar() const {
  ofPath path;

  // Alterner entre les points externes et internes
  for (int i = 0; i < numBranches_ * 2; ++i) {
    float angle = (i * M_PI / numBranches_) - M_PI / 2.0f; // Commence en haut
    float radius = (i % 2 == 0) ? outerRadius_ : innerRadius_;

    float x = radius * cos(angle);
    float y = radius * sin(angle);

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

scene::Bounds2D Star2D::boundsLocal2D() const {
  return scene::Bounds2D::fromCenterSize(glm::vec2(0, 0), glm::vec2(outerRadius_ * 2, outerRadius_ * 2));
}

scene::Bounds2D Star2D::boundsWorld2D() const {
  // Échantillonner tous les points de l'étoile
  glm::mat4 matrix = getTransformMatrix();

  scene::Bounds2D worldBounds;

  for (int i = 0; i < numBranches_ * 2; ++i) {
    float angle = (i * M_PI / numBranches_) - M_PI / 2.0f;
    float radius = (i % 2 == 0) ? outerRadius_ : innerRadius_;

    // Point sur le contour de l'étoile dans l'espace local (sans scale manuel)
    glm::vec2 localPoint(radius * cos(angle), radius * sin(angle));

    // Transformer en espace monde (la matrice contient déjà le scale)
    glm::vec4 worldPoint = matrix * glm::vec4(localPoint.x, localPoint.y, 0.0f, 1.0f);
    worldBounds.expandToInclude(glm::vec2(worldPoint.x, worldPoint.y));
  }

  return worldBounds;
}

} // namespace scene
