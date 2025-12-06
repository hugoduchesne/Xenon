#include "Ellipse2D.h"

#include "ofConstants.h"
#include "ofGraphics.h"
#include "ofMesh.h"
#include "render/Renderer.h" // Pour g_activeShader

#include <cmath>

namespace scene {

Ellipse2D::Ellipse2D(float radiusX, float radiusY, const std::string& name)
    : Object2D(name), radiusX_(radiusX), radiusY_(radiusY) {}

void Ellipse2D::update(float deltaTime) {
  // Rien à mettre à jour
}

void Ellipse2D::draw() const {
  if (!visible_)
    return;

  ofPushMatrix();
  ofPushStyle();

  applyTransform3D();
  drawEllipse();

  ofPopStyle();
  ofPopMatrix();
}

// Helper : dessiner l'ellipse fill + stroke
void Ellipse2D::drawEllipse() const {
  // Mode texture : dessiner avec UV mapping circulaire
  if (hasTexture() && texture_ && texture_->isAllocated()) {
    ofSetColor(255, 255, 255, 255); // Blanc pour ne pas teinter

    // Créer mesh pour ellipse texturée
    ofMesh mesh;
    mesh.setMode(OF_PRIMITIVE_TRIANGLE_FAN);

    const int segments = 64; // Résolution plus haute pour texture

    // Centre de l'ellipse
    mesh.addVertex(ofVec3f(0, 0, 0));
    mesh.addTexCoord(ofVec2f(0.5f, 0.5f));
    mesh.addColor(ofColor(255));

    for (int i = 0; i <= segments; i++) {
      float angle = (i / static_cast<float>(segments)) * TWO_PI;

      // Position du vertex (forme de l'ellipse)
      float x = cos(angle) * radiusX_;
      float y = sin(angle) * radiusY_;

      // UV mapping circulaire (0 à 1)
      float u = (cos(angle) + 1.0f) / 2.0f;
      float v = (sin(angle) + 1.0f) / 2.0f;

      mesh.addVertex(ofVec3f(x, y, 0));
      mesh.addTexCoord(ofVec2f(u, v));
      mesh.addColor(ofColor(255));
    }

    // Dessiner avec texture
    texture_->bind();
    mesh.draw();
    texture_->unbind();

    // Dessiner le stroke par-dessus
    if (strokeWidth_ > 0) {
      ofSetColor(strokeColor_);
      ofSetLineWidth(strokeWidth_);
      ofNoFill();
      ofDrawEllipse(0, 0, radiusX_ * 2, radiusY_ * 2);
    }
  }
  // Mode couleur (classique)
  else {
    if (filled_) {
      ofSetColor(fillColor_);
      ofFill();
      ofDrawEllipse(0, 0, radiusX_ * 2, radiusY_ * 2);
    }

    ofSetColor(strokeColor_);
    ofSetLineWidth(strokeWidth_);
    ofNoFill();
    ofDrawEllipse(0, 0, radiusX_ * 2, radiusY_ * 2);
  }
}

scene::Bounds2D Ellipse2D::boundsLocal2D() const {
  return scene::Bounds2D::fromCenterSize(glm::vec2(0, 0), glm::vec2(radiusX_ * 2, radiusY_ * 2));
}

scene::Bounds2D Ellipse2D::boundsWorld2D() const {
  // Pour une ellipse rotée, on doit échantillonner plusieurs points sur le contour
  // pour obtenir une bounding box correcte
  glm::mat4 matrix = getTransformMatrix();

  scene::Bounds2D worldBounds;

  // Échantillonner 32 points sur le contour de l'ellipse
  const int numSamples = 32;
  for (int i = 0; i < numSamples; ++i) {
    float angle = (i * TWO_PI) / numSamples;

    // Point sur le contour de l'ellipse dans l'espace local (sans scale manuel)
    glm::vec2 localPoint(radiusX_ * cos(angle), radiusY_ * sin(angle));

    // Transformer en espace monde (la matrice contient déjà le scale)
    glm::vec4 worldPoint = matrix * glm::vec4(localPoint.x, localPoint.y, 0.0f, 1.0f);
    worldBounds.expandToInclude(glm::vec2(worldPoint.x, worldPoint.y));
  }

  return worldBounds;
}

} // namespace scene
