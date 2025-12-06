#include "Triangle2D.h"

#include "ofGraphics.h"
#include "ofMesh.h"
#include "ofPath.h"
#include "render/Renderer.h" // Pour g_activeShader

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

  // Les 3 vertices du triangle
  glm::vec2 v0(0, -height / 2.0f);        // Sommet haut
  glm::vec2 v1(-halfSize, height / 2.0f); // Coin bas gauche
  glm::vec2 v2(halfSize, height / 2.0f);  // Coin bas droit

  // Mode texture : dessiner avec UV mapping plan
  if (hasTexture() && texture_ && texture_->isAllocated()) {
    ofSetColor(255, 255, 255, 255); // Blanc pour ne pas teinter

    // Calculer bounding box
    glm::vec2 min = glm::min(glm::min(v0, v1), v2);
    glm::vec2 max = glm::max(glm::max(v0, v1), v2);
    glm::vec2 size = max - min;

    // Créer mesh pour triangle texturé
    ofMesh mesh;
    mesh.setMode(OF_PRIMITIVE_TRIANGLES);

    // Ajouter les 3 vertices avec UV normalisés
    glm::vec2 uv0 = (v0 - min) / size;
    mesh.addVertex(ofVec3f(v0.x, v0.y, 0));
    mesh.addTexCoord(ofVec2f(uv0.x, uv0.y));
    mesh.addColor(ofColor(255));

    glm::vec2 uv1 = (v1 - min) / size;
    mesh.addVertex(ofVec3f(v1.x, v1.y, 0));
    mesh.addTexCoord(ofVec2f(uv1.x, uv1.y));
    mesh.addColor(ofColor(255));

    glm::vec2 uv2 = (v2 - min) / size;
    mesh.addVertex(ofVec3f(v2.x, v2.y, 0));
    mesh.addTexCoord(ofVec2f(uv2.x, uv2.y));
    mesh.addColor(ofColor(255));

    // Dessiner avec texture
    texture_->bind();
    mesh.draw();
    texture_->unbind();

    // Dessiner le stroke par-dessus
    if (strokeWidth_ > 0) {
      ofSetColor(strokeColor_);
      ofSetLineWidth(strokeWidth_);
      ofNoFill();
      ofBeginShape();
      ofVertex(v0.x, v0.y);
      ofVertex(v1.x, v1.y);
      ofVertex(v2.x, v2.y);
      ofEndShape(true);
    }
  }
  // Mode couleur (classique avec ofPath)
  else {
    ofPath path;
    path.moveTo(v0.x, v0.y);
    path.lineTo(v1.x, v1.y);
    path.lineTo(v2.x, v2.y);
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
