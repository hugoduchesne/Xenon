#include "Object2D.h"

#include "of3dGraphics.h"
#include "ofEasyCam.h"
#include "ofGraphics.h"
#include "render/Renderer.h" // Pour g_activeShader

namespace scene {

Object2D::Object2D(const std::string& name) : Object3D(name) {
  // Les objets 2D sont des plans avec Z=0
  // SceneNode initialise déjà avec (0, 0, 0), rotation (0, 0, 0), scale (1, 1, 1)
}

// === Helper commun pour toutes les primitives 2D ===

void Object2D::applyTransform3D() const {
  glm::vec3 pos = getLocalPosition();
  glm::vec3 rot = getLocalRotation(); // En radians
  glm::vec3 scale = getLocalScale();

  ofTranslate(pos);
  ofRotateXDeg(glm::degrees(rot.x));
  ofRotateYDeg(glm::degrees(rot.y));
  ofRotateZDeg(glm::degrees(rot.z));
  ofScale(scale.x, scale.y, scale.z);
}

// === Interface 2D : héritée de SceneObject (délègue automatiquement à SceneNode) ===
// Les méthodes getPosition/setPosition etc. sont maintenant dans SceneObject

// Implémentation de la bounding box 3D (override de Object3D)
scene::Bounds3D Object2D::boundsLocal() const {
  scene::Bounds2D bounds2D = boundsLocal2D();
  glm::vec2 min2D = bounds2D.min();
  glm::vec2 max2D = bounds2D.max();

  // Convertir en 3D avec Z=0 (épaisseur nulle) - la position Z sera appliquée dans boundsWorld()
  return scene::Bounds3D::fromMinMax(glm::vec3(min2D.x, min2D.y, 0.0f), glm::vec3(max2D.x, max2D.y, 0.0f));
}

scene::Bounds2D Object2D::boundsWorld2D() const {
  scene::Bounds2D localBounds = boundsLocal2D();

  // Utiliser la transformation 3D (mais on ignore Z)
  glm::mat4 matrix3D = getTransformMatrix();

  // Transformer les 4 coins de la bounding box locale
  glm::vec2 minCorner = localBounds.min();
  glm::vec2 maxCorner = localBounds.max();

  std::vector<glm::vec2> corners = {glm::vec2(minCorner.x, minCorner.y),
                                    glm::vec2(maxCorner.x, minCorner.y),
                                    glm::vec2(maxCorner.x, maxCorner.y),
                                    glm::vec2(minCorner.x, maxCorner.y)};

  scene::Bounds2D worldBounds;
  for (const auto& corner : corners) {
    glm::vec4 transformed = matrix3D * glm::vec4(corner.x, corner.y, 0.0f, 1.0f);
    worldBounds.expandToInclude(glm::vec2(transformed.x, transformed.y));
  }

  return worldBounds;
}

bool Object2D::hitTest(glm::vec2 worldPoint) const {
  // Utiliser la bounding box 3D et projeter sur 2D
  scene::Bounds3D bounds3D = boundsWorld();
  scene::Bounds2D bounds2D = scene::Bounds2D::fromMinMax(glm::vec2(bounds3D.min.x, bounds3D.min.y),
                                                         glm::vec2(bounds3D.max.x, bounds3D.max.y));
  return bounds2D.contains(worldPoint);
}

bool Object2D::hitTest3D(glm::vec2 screenPoint, const ofCamera& camera, const ofRectangle& viewport) const {
  // Projeter le point écran sur le plan Z de cet objet
  glm::vec3 objPos3D = getPosition3D();

  // Créer un rayon depuis la caméra (AVEC viewport pour screenToWorld)
  glm::vec3 nearPoint = camera.screenToWorld(glm::vec3(screenPoint.x, screenPoint.y, 0), viewport);
  glm::vec3 farPoint = camera.screenToWorld(glm::vec3(screenPoint.x, screenPoint.y, 1), viewport);
  glm::vec3 rayDir = glm::normalize(farPoint - nearPoint);
  glm::vec3 rayOrigin = nearPoint;

  if (std::abs(rayDir.z) > 0.0001f) {
    float t = (objPos3D.z - rayOrigin.z) / rayDir.z;
    glm::vec3 intersection = rayOrigin + t * rayDir;
    glm::vec2 worldPoint = glm::vec2(intersection.x, intersection.y);

    // Utiliser le hitTest 2D classique avec le point projeté
    return hitTest(worldPoint);
  }

  return false;
}

void Object2D::drawBounds(const ofColor& color) const {
  // Utiliser la bounding box 3D et la projeter sur l'écran
  scene::Bounds3D bounds3D = boundsWorld();

  // Obtenir les 8 coins de la bounding box 3D
  std::vector<glm::vec3> corners3D = {glm::vec3(bounds3D.min.x, bounds3D.min.y, bounds3D.min.z),
                                      glm::vec3(bounds3D.max.x, bounds3D.min.y, bounds3D.min.z),
                                      glm::vec3(bounds3D.max.x, bounds3D.max.y, bounds3D.min.z),
                                      glm::vec3(bounds3D.min.x, bounds3D.max.y, bounds3D.min.z),
                                      glm::vec3(bounds3D.min.x, bounds3D.min.y, bounds3D.max.z),
                                      glm::vec3(bounds3D.max.x, bounds3D.min.y, bounds3D.max.z),
                                      glm::vec3(bounds3D.max.x, bounds3D.max.y, bounds3D.max.z),
                                      glm::vec3(bounds3D.min.x, bounds3D.max.y, bounds3D.max.z)};

  // Projeter chaque coin sur l'écran
  std::vector<glm::vec2> screenCorners;
  for (const auto& corner3D : corners3D) {
    // Utiliser la projection 3D manuelle
    glm::vec2 screenPos = project3DToScreen(corner3D);
    screenCorners.push_back(screenPos);
  }

  // Calculer la bounding box 2D projetée
  if (!screenCorners.empty()) {
    scene::Bounds2D bounds;
    for (const auto& corner : screenCorners) {
      bounds.expandToInclude(corner);
    }

    ofPushStyle();
    ofNoFill();
    ofSetColor(color);
    ofSetLineWidth(1.0f);
    ofDrawRectangle(bounds.x, bounds.y, bounds.width(), bounds.height());
    ofPopStyle();
  }
}

glm::vec2 Object2D::project3DToScreen(const glm::vec3& worldPos) const {
  // Utiliser la projection 3D d'OpenFrameworks
  // Pour l'instant, utilisons une projection simple
  // TODO: Utiliser la caméra active pour la projection correcte
  return glm::vec2(worldPos.x, worldPos.y);
}

void Object2D::drawBounds3D(const ofCamera& camera, const ofColor& color) const {
  // Utiliser la bounding box 3D et la projeter sur l'écran avec la caméra
  scene::Bounds3D bounds3D = boundsWorld();

  ofPushStyle();
  ofNoFill();
  ofSetColor(color);
  ofSetLineWidth(2.0f);

  // Dessiner les 4 coins du rectangle 3D directement dans l'espace 3D
  // Face avant (Z min)
  ofDrawLine(bounds3D.min.x, bounds3D.min.y, bounds3D.min.z, bounds3D.max.x, bounds3D.min.y, bounds3D.min.z);
  ofDrawLine(bounds3D.max.x, bounds3D.min.y, bounds3D.min.z, bounds3D.max.x, bounds3D.max.y, bounds3D.min.z);
  ofDrawLine(bounds3D.max.x, bounds3D.max.y, bounds3D.min.z, bounds3D.min.x, bounds3D.max.y, bounds3D.min.z);
  ofDrawLine(bounds3D.min.x, bounds3D.max.y, bounds3D.min.z, bounds3D.min.x, bounds3D.min.y, bounds3D.min.z);

  // Si l'objet a une profondeur (max.z != min.z), dessiner la face arrière
  if (std::abs(bounds3D.max.z - bounds3D.min.z) > 0.001f) {
    // Face arrière (Z max)
    ofDrawLine(
        bounds3D.min.x, bounds3D.min.y, bounds3D.max.z, bounds3D.max.x, bounds3D.min.y, bounds3D.max.z);
    ofDrawLine(
        bounds3D.max.x, bounds3D.min.y, bounds3D.max.z, bounds3D.max.x, bounds3D.max.y, bounds3D.max.z);
    ofDrawLine(
        bounds3D.max.x, bounds3D.max.y, bounds3D.max.z, bounds3D.min.x, bounds3D.max.y, bounds3D.max.z);
    ofDrawLine(
        bounds3D.min.x, bounds3D.max.y, bounds3D.max.z, bounds3D.min.x, bounds3D.min.y, bounds3D.max.z);

    // Lignes de connexion entre les faces
    ofDrawLine(
        bounds3D.min.x, bounds3D.min.y, bounds3D.min.z, bounds3D.min.x, bounds3D.min.y, bounds3D.max.z);
    ofDrawLine(
        bounds3D.max.x, bounds3D.min.y, bounds3D.min.z, bounds3D.max.x, bounds3D.min.y, bounds3D.max.z);
    ofDrawLine(
        bounds3D.max.x, bounds3D.max.y, bounds3D.min.z, bounds3D.max.x, bounds3D.max.y, bounds3D.max.z);
    ofDrawLine(
        bounds3D.min.x, bounds3D.max.y, bounds3D.min.z, bounds3D.min.x, bounds3D.max.y, bounds3D.max.z);
  }

  ofPopStyle();
}

} // namespace scene
