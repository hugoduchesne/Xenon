#include "Line2D.h"

#include "ofGraphics.h"
#include "render/Renderer.h" // Pour g_activeShader

#include <cmath>

namespace scene {

Line2D::Line2D(float length, const std::string& name) : Object2D(name), length_(length) {}

void Line2D::update(float deltaTime) {
  // Rien à mettre à jour
}

void Line2D::draw() const {
  if (!visible_)
    return;

  ofPushMatrix();
  ofPushStyle();

  applyTransform3D();

  // Dessiner la ligne (centrée)
  ofSetColor(strokeColor_);
  ofSetLineWidth(strokeWidth_);
  ofDrawLine(-length_ / 2.0f, 0, length_ / 2.0f, 0);

  ofPopStyle();
  ofPopMatrix();
}

scene::Bounds2D Line2D::boundsLocal2D() const {
  float halfWidth = length_ / 2.0f;
  float halfHeight = strokeWidth_ / 2.0f;
  return scene::Bounds2D::fromCenterSize(glm::vec2(0, 0), glm::vec2(length_, strokeWidth_));
}

scene::Bounds2D Line2D::boundsWorld2D() const {
  // Transformer les deux extrémités de la ligne
  glm::mat4 matrix = getTransformMatrix();

  scene::Bounds2D worldBounds;

  // Point de départ (sans scale manuel)
  glm::vec2 start(-length_ / 2.0f, 0);
  glm::vec4 worldStart = matrix * glm::vec4(start.x, start.y, 0.0f, 1.0f);
  worldBounds.expandToInclude(glm::vec2(worldStart.x, worldStart.y));

  // Point d'arrivée (sans scale manuel)
  glm::vec2 end(length_ / 2.0f, 0);
  glm::vec4 worldEnd = matrix * glm::vec4(end.x, end.y, 0.0f, 1.0f);
  worldBounds.expandToInclude(glm::vec2(worldEnd.x, worldEnd.y));

  return worldBounds;
}

} // namespace scene
