#include "Star2D.h"

#include "ofConstants.h"
#include "ofGraphics.h"
#include "ofMesh.h"
#include "ofPath.h"
#include "render/Renderer.h" // Pour g_activeShader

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
  // Calculer les vertices de l'étoile
  std::vector<glm::vec2> vertices;
  vertices.reserve(numBranches_ * 2);

  for (int i = 0; i < numBranches_ * 2; ++i) {
    float angle = (i * PI / numBranches_) - PI / 2.0f; // Commence en haut
    float radius = (i % 2 == 0) ? outerRadius_ : innerRadius_;

    float x = radius * cos(angle);
    float y = radius * sin(angle);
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

    // Utiliser ofPath pour tesselation correcte (étoile = concave)
    ofPath path;
    for (size_t i = 0; i < vertices.size(); ++i) {
      if (i == 0) {
        path.moveTo(vertices[i].x, vertices[i].y);
      } else {
        path.lineTo(vertices[i].x, vertices[i].y);
      }
    }
    path.close();

    // Tesselate pour obtenir un mesh triangulé
    ofMesh mesh = path.getTessellation();

    // Définir les coordonnées UV et couleurs pour chaque vertex
    for (size_t i = 0; i < mesh.getNumVertices(); ++i) {
      ofVec3f vertex = mesh.getVertex(i);

      // UV mapping bbox : normaliser dans [0,1]
      glm::vec2 uv = (glm::vec2(vertex.x, vertex.y) - min) / size;

      // Si pas assez de texcoords/colors, les ajouter
      if (i >= mesh.getNumTexCoords()) {
        mesh.addTexCoord(ofVec2f(uv.x, uv.y));
      } else {
        mesh.setTexCoord(i, ofVec2f(uv.x, uv.y));
      }

      if (i >= mesh.getNumColors()) {
        mesh.addColor(ofColor(255));
      } else {
        mesh.setColor(i, ofColor(255));
      }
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

scene::Bounds2D Star2D::boundsLocal2D() const {
  return scene::Bounds2D::fromCenterSize(glm::vec2(0, 0), glm::vec2(outerRadius_ * 2, outerRadius_ * 2));
}

scene::Bounds2D Star2D::boundsWorld2D() const {
  // Échantillonner tous les points de l'étoile
  glm::mat4 matrix = getTransformMatrix();

  scene::Bounds2D worldBounds;

  for (int i = 0; i < numBranches_ * 2; ++i) {
    float angle = (i * PI / numBranches_) - PI / 2.0f;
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
