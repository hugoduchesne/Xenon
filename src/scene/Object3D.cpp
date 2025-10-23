#include "Object3D.h"

#include "ofMain.h"

namespace scene {

Object3D::Object3D(const std::string& name) : SceneObject(name) {
  // setName() est appelé par SceneObject(name)
}

// Les méthodes 2D sont héritées de SceneObject (projections depuis SceneNode)

void Object3D::update(float deltaTime) {
  // Rien à faire par défaut (peut être override par classes dérivées)
}

void Object3D::draw() const {
  if (!visible_)
    return;

  ofPushMatrix();
  ofPushStyle();

  // Appliquer la transformation 3D depuis SceneNode (radians → degrés)
  glm::vec3 pos = getLocalPosition();
  glm::vec3 rot = getLocalRotation(); // En radians
  glm::vec3 scale = getLocalScale();

  ofTranslate(pos);
  ofRotateXDeg(glm::degrees(rot.x));
  ofRotateYDeg(glm::degrees(rot.y));
  ofRotateZDeg(glm::degrees(rot.z));
  ofScale(scale);

  // Style de rendu
  ofSetColor(color_);
  if (wireframe_) {
    ofSetPolyMode(OF_POLY_WINDING_ODD);
  }

  // Méthode virtuelle pour le rendu spécifique
  // À implémenter dans les classes dérivées

  ofPopStyle();
  ofPopMatrix();
}

bool Object3D::hitTest(glm::vec2 worldPoint) const {
  if (!visible_)
    return false;

  // Obtenir les bounds en 3D transformés
  scene::Bounds3D bounds = boundsWorld();

  // Projeter en 2D (on ignore Z pour le hit test 2D)
  glm::vec2 min2D(bounds.min.x, bounds.min.y);
  glm::vec2 max2D(bounds.max.x, bounds.max.y);

  // Debug (décommenter pour diagnostiquer)
  // ofLogNotice("Object3D") << getName() << " HitTest: point=" << worldPoint << " bounds=[" << min2D << " to
  // " << max2D << "]";

  // Test de contenance 2D
  return worldPoint.x >= min2D.x && worldPoint.x <= max2D.x && worldPoint.y >= min2D.y
         && worldPoint.y <= max2D.y;
}

bool Object3D::hitTestRay(const glm::vec3& rayOrigin, const glm::vec3& rayDir) const {
  if (!visible_)
    return false;

  // Obtenir la bounding box en espace monde
  scene::Bounds3D worldBounds = boundsWorld();

  if (!worldBounds.isValid()) {
    return false;
  }

  // Ray-Box intersection (algorithme slab method)
  // Source: https://tavianator.com/2011/ray_box.html
  glm::vec3 invDir = glm::vec3(1.0f) / rayDir;
  glm::vec3 tMin = (worldBounds.min - rayOrigin) * invDir;
  glm::vec3 tMax = (worldBounds.max - rayOrigin) * invDir;

  glm::vec3 t1 = glm::min(tMin, tMax);
  glm::vec3 t2 = glm::max(tMin, tMax);

  float tNear = glm::max(glm::max(t1.x, t1.y), t1.z);
  float tFar = glm::min(glm::min(t2.x, t2.y), t2.z);

  // Intersection si tNear <= tFar et tFar >= 0
  return tNear <= tFar && tFar >= 0.0f;
}

glm::mat4 Object3D::getTransformMatrix() const {
  // Délègue à SceneNode (qui calcule déjà la matrice locale)
  return getWorldTransform();
}

scene::Bounds3D Object3D::boundsWorld() const {
  // Obtenir les bounds locaux
  scene::Bounds3D localBounds = boundsLocal();

  // Transformer les 8 coins du bounds avec la matrice de transformation
  glm::mat4 matrix = getTransformMatrix();

  scene::Bounds3D worldBounds;

  // Les 8 coins du cube de bounding box
  glm::vec3 corners[8] = {glm::vec3(localBounds.min.x, localBounds.min.y, localBounds.min.z),
                          glm::vec3(localBounds.max.x, localBounds.min.y, localBounds.min.z),
                          glm::vec3(localBounds.min.x, localBounds.max.y, localBounds.min.z),
                          glm::vec3(localBounds.max.x, localBounds.max.y, localBounds.min.z),
                          glm::vec3(localBounds.min.x, localBounds.min.y, localBounds.max.z),
                          glm::vec3(localBounds.max.x, localBounds.min.y, localBounds.max.z),
                          glm::vec3(localBounds.min.x, localBounds.max.y, localBounds.max.z),
                          glm::vec3(localBounds.max.x, localBounds.max.y, localBounds.max.z)};

  // Transformer tous les coins et créer le nouveau bounds
  for (int i = 0; i < 8; ++i) {
    glm::vec4 transformedCorner = matrix * glm::vec4(corners[i], 1.0f);
    worldBounds.expandToInclude(glm::vec3(transformedCorner));
  }

  return worldBounds;
}

void Object3D::drawBounds(const ofColor& color) const {
  if (!visible_)
    return;

  scene::Bounds3D bounds = boundsWorld();

  ofPushStyle();
  ofSetColor(color);
  ofNoFill();
  ofSetLineWidth(2.0f);

  // Dessiner une boîte wireframe
  glm::vec3 center = bounds.center();
  glm::vec3 size = bounds.size();

  ofPushMatrix();
  ofTranslate(center);
  ofDrawBox(size.x, size.y, size.z);
  ofPopMatrix();

  ofPopStyle();
}

} // namespace scene
