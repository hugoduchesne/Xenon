#include "Polygon2D.h"

#include "ofConstants.h"
#include "ofGraphics.h"
#include "ofMesh.h"
#include "ofPath.h"
#include "render/Renderer.h" // Pour g_activeShader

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
  // Calculer les vertices du polygone
  std::vector<glm::vec2> vertices;
  vertices.reserve(numSides_);

  for (int i = 0; i < numSides_; ++i) {
    float angle = (i * 2.0f * PI / numSides_) - PI / 2.0f; // Commence en haut
    float x = radius_ * cos(angle);
    float y = radius_ * sin(angle);
    vertices.push_back(glm::vec2(x, y));
  }

  // Mode texture : dessiner avec UV mapping bbox
  if (hasTexture() && texture_ && texture_->isAllocated()) {
    ofSetColor(255, 255, 255, 255); // Blanc pour ne pas teinter

    // Calculer bounding box des vertices
    glm::vec2 min(FLT_MAX, FLT_MAX);
    glm::vec2 max(-FLT_MAX, -FLT_MAX);

    for (const auto& v : vertices) {
      min = glm::min(min, v);
      max = glm::max(max, v);
    }

    glm::vec2 size = max - min;

    // Créer mesh pour polygone texturé
    ofMesh mesh;
    mesh.setMode(OF_PRIMITIVE_TRIANGLE_FAN);

    for (const auto& v : vertices) {
      // UV mapping bbox : normaliser dans [0,1]
      glm::vec2 uv = (v - min) / size;

      mesh.addVertex(ofVec3f(v.x, v.y, 0));
      mesh.addTexCoord(ofVec2f(uv.x, uv.y));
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
      ofBeginShape();
      for (const auto& v : vertices) {
        ofVertex(v.x, v.y);
      }
      ofEndShape(true);
    }
  }
  // Mode couleur (classique avec ofPath)
  else {
    ofPath path;
    path.setCircleResolution(numSides_);

    for (size_t i = 0; i < vertices.size(); ++i) {
      if (i == 0) {
        path.moveTo(vertices[i].x, vertices[i].y);
      } else {
        path.lineTo(vertices[i].x, vertices[i].y);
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
}

scene::Bounds2D Polygon2D::boundsLocal2D() const {
  return scene::Bounds2D::fromCenterSize(glm::vec2(0, 0), glm::vec2(radius_ * 2, radius_ * 2));
}

scene::Bounds2D Polygon2D::boundsWorld2D() const {
  // Échantillonner tous les points du polygone
  glm::mat4 matrix = getTransformMatrix();

  scene::Bounds2D worldBounds;

  for (int i = 0; i < numSides_; ++i) {
    float angle = (i * 2.0f * PI / numSides_) - PI / 2.0f;

    // Point sur le contour du polygone dans l'espace local (sans scale manuel)
    glm::vec2 localPoint(radius_ * cos(angle), radius_ * sin(angle));

    // Transformer en espace monde (la matrice contient déjà le scale)
    glm::vec4 worldPoint = matrix * glm::vec4(localPoint.x, localPoint.y, 0.0f, 1.0f);
    worldBounds.expandToInclude(glm::vec2(worldPoint.x, worldPoint.y));
  }

  return worldBounds;
}

} // namespace scene
