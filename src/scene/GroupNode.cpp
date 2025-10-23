#include "GroupNode.h"

#include "Object2D.h"
#include "Object3D.h"
#include "ofMain.h"

#include <glm/gtc/matrix_transform.hpp>

namespace scene {

GroupNode::GroupNode(const std::string& name) : SceneObject(name) {}

void GroupNode::update(float deltaTime) {
  // Mettre à jour tous les enfants
  for (const auto& child : getChildren()) {
    if (auto* sceneObj = dynamic_cast<SceneObject*>(child.get())) {
      sceneObj->update(deltaTime);
    }
  }
}

void GroupNode::draw() const {
  // Appliquer la transformation du groupe
  ofPushMatrix();

  glm::vec3 pos = getLocalPosition();
  glm::vec3 rot = getLocalRotation();
  glm::vec3 scale = getLocalScale();

  ofTranslate(pos);
  ofRotateXDeg(glm::degrees(rot.x));
  ofRotateYDeg(glm::degrees(rot.y));
  ofRotateZDeg(glm::degrees(rot.z));
  ofScale(scale);

  // Dessiner tous les enfants (qui appliqueront leurs transformations locales)
  for (const auto& child : getChildren()) {
    if (auto* sceneObj = dynamic_cast<SceneObject*>(child.get())) {
      sceneObj->draw();
    }
  }

  ofPopMatrix();
}

Bounds3D GroupNode::getBounds() const {
  Bounds3D result; // Invalide par défaut

  for (const auto& child : getChildren()) {
    scene::Bounds3D childBounds;
    scene::SceneObject* sceneObj = dynamic_cast<scene::SceneObject*>(child.get());

    if (!sceneObj) {
      continue; // Pas un SceneObject, ignorer
    }

    // ✅ CORRECTION : Obtenir les bounds de l'enfant selon son type
    if (auto* groupChild = dynamic_cast<GroupNode*>(child.get())) {
      // Pour un groupe enfant, récursion
      childBounds = groupChild->getBounds();
    } else if (auto* obj3D = dynamic_cast<scene::Object3D*>(child.get())) {
      // Pour un Object3D (inclut Object2D qui hérite de Object3D), utiliser boundsLocal()
      childBounds = obj3D->boundsLocal();
    } else {
      // Type inconnu, ignorer
      continue;
    }

    if (!childBounds.isValid()) {
      continue;
    }

    // ✅ Transformer les bounds de l'enfant selon sa transformation locale
    // Les bounds sont dans l'espace local de l'enfant, il faut les transformer
    // dans l'espace local du groupe en utilisant la transformation de l'enfant
    glm::vec3 childPos = sceneObj->getLocalPosition();
    glm::vec3 childRot = sceneObj->getLocalRotation();
    glm::vec3 childScale = sceneObj->getLocalScale();

    // Construire la matrice de transformation de l'enfant (Local → Parent)
    glm::mat4 childTransform = glm::mat4(1.0f);
    childTransform = glm::translate(childTransform, childPos);
    childTransform = glm::rotate(childTransform, childRot.z, glm::vec3(0, 0, 1));
    childTransform = glm::rotate(childTransform, childRot.y, glm::vec3(0, 1, 0));
    childTransform = glm::rotate(childTransform, childRot.x, glm::vec3(1, 0, 0));
    childTransform = glm::scale(childTransform, childScale);

    // Transformer les 8 coins du bounds de l'enfant
    glm::vec3 corners[8] = {glm::vec3(childBounds.min.x, childBounds.min.y, childBounds.min.z),
                            glm::vec3(childBounds.max.x, childBounds.min.y, childBounds.min.z),
                            glm::vec3(childBounds.min.x, childBounds.max.y, childBounds.min.z),
                            glm::vec3(childBounds.max.x, childBounds.max.y, childBounds.min.z),
                            glm::vec3(childBounds.min.x, childBounds.min.y, childBounds.max.z),
                            glm::vec3(childBounds.max.x, childBounds.min.y, childBounds.max.z),
                            glm::vec3(childBounds.min.x, childBounds.max.y, childBounds.max.z),
                            glm::vec3(childBounds.max.x, childBounds.max.y, childBounds.max.z)};

    // Transformer chaque coin et l'ajouter aux bounds du groupe
    for (int i = 0; i < 8; ++i) {
      glm::vec4 transformedCorner = childTransform * glm::vec4(corners[i], 1.0f);
      result.expandToInclude(glm::vec3(transformedCorner));
    }
  }

  return result;
}

bool GroupNode::hitTest(glm::vec2 worldPoint) const {
  // ✅ CORRECTION : Utiliser la matrice de transformation complète (position + rotation + scale)
  // pour transformer le point monde en point local au groupe

  // Calculer la matrice de transformation du groupe (Local → World)
  glm::vec3 pos = getLocalPosition();
  glm::vec3 rot = getLocalRotation();
  glm::vec3 scale = getLocalScale();

  // Construction de la matrice de transformation (ordre TRS)
  glm::mat4 transform = glm::mat4(1.0f);
  transform = glm::translate(transform, pos);
  // ✅ getLocalRotation() retourne déjà des RADIANS, pas besoin de glm::radians()
  transform = glm::rotate(transform, rot.z, glm::vec3(0, 0, 1));
  transform = glm::rotate(transform, rot.y, glm::vec3(0, 1, 0));
  transform = glm::rotate(transform, rot.x, glm::vec3(1, 0, 0));
  transform = glm::scale(transform, scale);

  // Inverser la matrice pour obtenir World → Local
  glm::mat4 inverseTransform = glm::inverse(transform);

  // Transformer le point monde en point local (2D → 3D, puis applique inverse, puis retour 2D)
  glm::vec4 worldPoint4 = glm::vec4(worldPoint.x, worldPoint.y, 0.0f, 1.0f);
  glm::vec4 localPoint4 = inverseTransform * worldPoint4;
  glm::vec2 localPoint = glm::vec2(localPoint4.x, localPoint4.y);

  // Tester tous les enfants avec le point local (ordre inverse = z-order)
  for (auto it = getChildren().rbegin(); it != getChildren().rend(); ++it) {
    const auto& child = *it;

    // Tester l'enfant (qu'il soit GroupNode ou SceneObject)
    if (auto* sceneObj = dynamic_cast<SceneObject*>(child.get())) {
      if (sceneObj->hitTest(localPoint)) {
        return true;
      }
    }
  }

  return false;
}

bool GroupNode::hitTestRay(const glm::vec3& rayOrigin, const glm::vec3& rayDir) const {
  // Calculer la bounding box du groupe en espace monde
  Bounds3D localBounds = getBounds();

  if (!localBounds.isValid()) {
    return false;
  }

  // Transformer la bounding box en espace monde
  glm::vec3 pos = getLocalPosition();
  glm::vec3 rot = getLocalRotation();
  glm::vec3 scale = getLocalScale();

  // Construire la matrice de transformation (Local → World)
  glm::mat4 transform = glm::mat4(1.0f);
  transform = glm::translate(transform, pos);
  transform = glm::rotate(transform, rot.z, glm::vec3(0, 0, 1));
  transform = glm::rotate(transform, rot.y, glm::vec3(0, 1, 0));
  transform = glm::rotate(transform, rot.x, glm::vec3(1, 0, 0));
  transform = glm::scale(transform, scale);

  // Transformer les 8 coins du bounds local en espace monde
  glm::vec3 corners[8] = {glm::vec3(localBounds.min.x, localBounds.min.y, localBounds.min.z),
                          glm::vec3(localBounds.max.x, localBounds.min.y, localBounds.min.z),
                          glm::vec3(localBounds.min.x, localBounds.max.y, localBounds.min.z),
                          glm::vec3(localBounds.max.x, localBounds.max.y, localBounds.min.z),
                          glm::vec3(localBounds.min.x, localBounds.min.y, localBounds.max.z),
                          glm::vec3(localBounds.max.x, localBounds.min.y, localBounds.max.z),
                          glm::vec3(localBounds.min.x, localBounds.max.y, localBounds.max.z),
                          glm::vec3(localBounds.max.x, localBounds.max.y, localBounds.max.z)};

  // Calculer la AABB englobante en espace monde
  Bounds3D worldBounds;
  for (int i = 0; i < 8; ++i) {
    glm::vec4 transformedCorner = transform * glm::vec4(corners[i], 1.0f);
    worldBounds.expandToInclude(glm::vec3(transformedCorner));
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

void GroupNode::drawBounds(const ofColor& color) const {
  // Calculer les bounds du groupe (en espace local)
  Bounds3D bounds = getBounds();

  if (!bounds.isValid()) {
    return; // Pas de bounds valides, rien à dessiner
  }

  // ✅ Appliquer la transformation du groupe pour dessiner en espace monde
  ofPushMatrix();

  glm::vec3 pos = getLocalPosition();
  glm::vec3 rot = getLocalRotation();
  glm::vec3 scale = getLocalScale();

  ofTranslate(pos);
  ofRotateXDeg(glm::degrees(rot.x));
  ofRotateYDeg(glm::degrees(rot.y));
  ofRotateZDeg(glm::degrees(rot.z));
  ofScale(scale);

  // Dessiner une boîte englobante 3D
  ofPushStyle();
  ofNoFill();
  ofSetColor(color);
  ofSetLineWidth(2.0f);

  // ✅ min et max sont des membres publics, pas des fonctions
  glm::vec3 minPoint = bounds.min;
  glm::vec3 maxPoint = bounds.max;

  // Dessiner les 12 arêtes d'une boîte 3D
  // Face avant (Z = maxPoint.z)
  ofDrawLine(minPoint.x, minPoint.y, maxPoint.z, maxPoint.x, minPoint.y, maxPoint.z);
  ofDrawLine(maxPoint.x, minPoint.y, maxPoint.z, maxPoint.x, maxPoint.y, maxPoint.z);
  ofDrawLine(maxPoint.x, maxPoint.y, maxPoint.z, minPoint.x, maxPoint.y, maxPoint.z);
  ofDrawLine(minPoint.x, maxPoint.y, maxPoint.z, minPoint.x, minPoint.y, maxPoint.z);

  // Face arrière (Z = minPoint.z)
  ofDrawLine(minPoint.x, minPoint.y, minPoint.z, maxPoint.x, minPoint.y, minPoint.z);
  ofDrawLine(maxPoint.x, minPoint.y, minPoint.z, maxPoint.x, maxPoint.y, minPoint.z);
  ofDrawLine(maxPoint.x, maxPoint.y, minPoint.z, minPoint.x, maxPoint.y, minPoint.z);
  ofDrawLine(minPoint.x, maxPoint.y, minPoint.z, minPoint.x, minPoint.y, minPoint.z);

  // Arêtes de connexion (avant ↔ arrière)
  ofDrawLine(minPoint.x, minPoint.y, minPoint.z, minPoint.x, minPoint.y, maxPoint.z);
  ofDrawLine(maxPoint.x, minPoint.y, minPoint.z, maxPoint.x, minPoint.y, maxPoint.z);
  ofDrawLine(maxPoint.x, maxPoint.y, minPoint.z, maxPoint.x, maxPoint.y, maxPoint.z);
  ofDrawLine(minPoint.x, maxPoint.y, minPoint.z, minPoint.x, maxPoint.y, maxPoint.z);

  ofPopStyle();
  ofPopMatrix(); // ✅ Restaurer la matrice de transformation
}

} // namespace scene
