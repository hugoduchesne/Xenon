#include "Gizmo.h"

#include "of3dGraphics.h"
#include "of3dUtils.h"
#include "ofCamera.h"
#include "ofGraphics.h"

#include <limits>

namespace tools {

// Fonction utilitaire : distance d'un point à un segment
static float distanceToSegment(const glm::vec2& point, const glm::vec2& segStart, const glm::vec2& segEnd) {
  glm::vec2 segVec = segEnd - segStart;
  glm::vec2 pointVec = point - segStart;

  float segLengthSq = glm::dot(segVec, segVec);
  if (segLengthSq < 0.0001f)
    return glm::length(pointVec); // Segment dégénéré

  float t = glm::clamp(glm::dot(pointVec, segVec) / segLengthSq, 0.0f, 1.0f);
  glm::vec2 projection = segStart + t * segVec;

  return glm::length(point - projection);
}

Gizmo::Gizmo() {}

void Gizmo::drawTranslate(const glm::vec3& position, float size) {
  ofPushStyle();

  // Dessiner en 3D (comme ScaleTool - le bon exemple)

  // Axe X (rouge) - flèche vers +X
  drawArrow(position, position + glm::vec3(size, 0, 0), colorX(), kGizmoLineWidth);

  // Axe Y (vert) - flèche vers +Y
  drawArrow(position, position + glm::vec3(0, size, 0), colorY(), kGizmoLineWidth);

  // Axe Z (bleu) - flèche vers +Z
  drawArrow(position, position + glm::vec3(0, 0, size), colorZ(), kGizmoLineWidth);

  // Centre (petit cercle blanc)
  ofSetColor(ofColor::white);
  ofFill();
  ofDrawCircle(position.x, position.y, position.z, kGizmoCenterSize);

  ofPopStyle();
}

void Gizmo::drawRotate(const glm::vec3& position, float radius) {
  ofPushStyle();
  ofNoFill();
  ofSetLineWidth(kGizmoLineWidth);

  // Cercle X (rotation autour de X) - rouge
  drawCircle(position, glm::vec3(1, 0, 0), radius, colorX());

  // Cercle Y (rotation autour de Y) - vert
  drawCircle(position, glm::vec3(0, 1, 0), radius, colorY());

  // Cercle Z (rotation autour de Z) - bleu
  drawCircle(position, glm::vec3(0, 0, 1), radius, colorZ());

  // Centre
  ofFill();
  ofSetColor(ofColor::white);
  ofDrawCircle(position.x, position.y, position.z, kGizmoCenterSize);

  ofPopStyle();
}

void Gizmo::drawScale(const glm::vec3& position, float size) {
  ofPushStyle();

  // Axe X (rouge) avec cube au bout
  ofSetColor(colorX());
  ofSetLineWidth(kGizmoLineWidth);
  ofDrawLine(position.x, position.y, position.z, position.x + size, position.y, position.z);
  drawCube(position + glm::vec3(size, 0, 0), kGizmoCubeSize, colorX());

  // Axe Y (vert) avec cube au bout
  ofSetColor(colorY());
  ofDrawLine(position.x, position.y, position.z, position.x, position.y + size, position.z);
  drawCube(position + glm::vec3(0, size, 0), kGizmoCubeSize, colorY());

  // Axe Z (bleu) avec cube au bout
  ofSetColor(colorZ());
  ofDrawLine(position.x, position.y, position.z, position.x, position.y, position.z + size);
  drawCube(position + glm::vec3(0, 0, size), kGizmoCubeSize, colorZ());

  // Centre
  ofSetColor(ofColor::white);
  ofFill();
  ofDrawCircle(position.x, position.y, position.z, kGizmoCenterSize);

  ofPopStyle();
}

GizmoType Gizmo::hitTest(GizmoMode mode,
                         const glm::vec2& screenPos,
                         const glm::vec3& gizmoPos,
                         float size,
                         const ofCamera* camera,
                         float viewportHeight) const {
  // Si viewportHeight n'est pas fournie, utiliser la hauteur de la fenêtre
  if (viewportHeight == 0.0f) {
    viewportHeight = ofGetHeight();
  }

  // Projeter gizmoPos 3D en 2D écran
  glm::vec2 center2D;
  if (camera) {
    // Utiliser la caméra pour projeter 3D→2D écran
    glm::vec3 screenPos3D = camera->worldToScreen(gizmoPos);
    center2D = glm::vec2(screenPos3D.x, screenPos3D.y);
    ofLogNotice("Gizmo") << "hitTest - gizmoPos: (" << gizmoPos.x << ", " << gizmoPos.y << ", " << gizmoPos.z
                         << ")";
    ofLogNotice("Gizmo") << "  → center2D projeté BRUT: (" << center2D.x << ", " << center2D.y << ")";
    ofLogNotice("Gizmo") << "  → screenPos souris BRUT: (" << screenPos.x << ", " << screenPos.y << ")";

    // ✅ IMPORTANT : worldToScreen() retourne Y en coordonnées OpenGL (bottom-up)
    // mais screenPos est en coordonnées OF (top-down) !
    // Il faut convertir center2D en top-down aussi, en utilisant la hauteur du viewport
    center2D.y = viewportHeight - center2D.y;
    ofLogNotice("Gizmo") << "  → center2D CORRIGÉ (top-down): (" << center2D.x << ", " << center2D.y << ")";
    ofLogNotice("Gizmo") << "  → viewportHeight utilisée: " << viewportHeight;
  } else {
    // Fallback : projection simple (ignorer Z)
    center2D = glm::vec2(gizmoPos.x, gizmoPos.y);
  }

  // ✅ IMPORTANT : Calculer la taille du gizmo EN PIXELS À L'ÉCRAN
  // Le 'size' passé est en unités monde (cm), mais on doit calculer combien ça fait en pixels
  float screenSize = size; // Par défaut (si pas de caméra)
  if (camera) {
    // Projeter un point à 'size' unités du centre sur l'axe X
    glm::vec3 sizeTestPoint = gizmoPos + glm::vec3(size, 0, 0);
    glm::vec3 sizeTestScreen = camera->worldToScreen(sizeTestPoint);
    glm::vec2 sizeTest2D(sizeTestScreen.x, sizeTestScreen.y);

    // Calculer la distance en pixels entre le centre et ce point
    screenSize = glm::length(sizeTest2D - center2D);
    ofLogNotice("Gizmo") << "  → size monde: " << size << " → size écran: " << screenSize << " pixels";
  }

  // ✅ Threshold réduit avec une meilleure logique de sélection
  // On va tester TOUS les axes et retourner le PLUS PROCHE
  float threshold = glm::max(screenSize * 0.3f, 12.0f);
  ofLogNotice("Gizmo") << "  → threshold adaptatif: " << threshold << " pixels";

  // Helper pour projeter 3D→2D
  auto projectTo2D = [&](const glm::vec3& pos3D) -> glm::vec2 {
    if (camera) {
      glm::vec3 screen3D = camera->worldToScreen(pos3D);
      // ✅ Convertir Y de bottom-up (OpenGL) vers top-down (OF)
      return glm::vec2(screen3D.x, viewportHeight - screen3D.y);
    }
    return glm::vec2(pos3D.x, pos3D.y);
  };

  switch (mode) {
  case GizmoMode::Translate: {
    // ✅ CORRECTION : Tester TOUS les axes et retourner le PLUS PROCHE
    float minDistance = std::numeric_limits<float>::max();
    GizmoType closestAxis = GizmoType::None;

    // Axe X (horizontal vers la droite)
    glm::vec2 axisXEnd = projectTo2D(gizmoPos + glm::vec3(size, 0, 0));
    float distX = distanceToSegment(screenPos, center2D, axisXEnd);
    ofLogNotice("Gizmo") << "  → Axe X: end=(" << axisXEnd.x << ", " << axisXEnd.y << ") dist=" << distX;
    if (distX < minDistance) {
      minDistance = distX;
      closestAxis = GizmoType::TranslateX;
    }

    // Axe Y (vertical vers le haut)
    glm::vec2 axisYEnd = projectTo2D(gizmoPos + glm::vec3(0, size, 0));
    float distY = distanceToSegment(screenPos, center2D, axisYEnd);
    ofLogNotice("Gizmo") << "  → Axe Y: end=(" << axisYEnd.x << ", " << axisYEnd.y << ") dist=" << distY;
    if (distY < minDistance) {
      minDistance = distY;
      closestAxis = GizmoType::TranslateY;
    }

    // Axe Z (diagonal vers le haut-gauche en 2D, mais vraiment en profondeur)
    glm::vec2 axisZEnd = projectTo2D(gizmoPos + glm::vec3(0, 0, size));
    float distZ = distanceToSegment(screenPos, center2D, axisZEnd);
    ofLogNotice("Gizmo") << "  → Axe Z: end=(" << axisZEnd.x << ", " << axisZEnd.y << ") dist=" << distZ;
    if (distZ < minDistance) {
      minDistance = distZ;
      closestAxis = GizmoType::TranslateZ;
    }

    ofLogNotice("Gizmo") << "  → Plus proche: " << (int) closestAxis << " avec distance: " << minDistance;

    // Retourner l'axe le plus proche SI il est dans le threshold
    if (minDistance < threshold) {
      return closestAxis;
    }
    break;
  }

  case GizmoMode::Rotate: {
    // Pour la rotation, on teste la proximité au contour des 3 cercles
    // On échantillonne plusieurs points sur chaque cercle et on trouve le plus proche

    float minDistance = std::numeric_limits<float>::max();
    GizmoType closestAxis = GizmoType::None;

    // Tester les 3 cercles avec plusieurs échantillons
    const int numSamples = 16;
    const float angleStep = 2.0f * 3.14159f / numSamples;

    // Cercle X (rotation autour de X) - plan YZ
    for (int i = 0; i < numSamples; ++i) {
      float angle = i * angleStep;
      glm::vec3 pointOnCircle = gizmoPos + glm::vec3(0, size * cos(angle), size * sin(angle));
      glm::vec2 projected = projectTo2D(pointOnCircle);
      float dist = glm::length(screenPos - projected);
      if (dist < minDistance) {
        minDistance = dist;
        closestAxis = GizmoType::RotateX;
      }
    }

    // Cercle Y (rotation autour de Y) - plan XZ
    for (int i = 0; i < numSamples; ++i) {
      float angle = i * angleStep;
      glm::vec3 pointOnCircle = gizmoPos + glm::vec3(size * cos(angle), 0, size * sin(angle));
      glm::vec2 projected = projectTo2D(pointOnCircle);
      float dist = glm::length(screenPos - projected);
      if (dist < minDistance) {
        minDistance = dist;
        closestAxis = GizmoType::RotateY;
      }
    }

    // Cercle Z (rotation autour de Z) - plan XY
    for (int i = 0; i < numSamples; ++i) {
      float angle = i * angleStep;
      glm::vec3 pointOnCircle = gizmoPos + glm::vec3(size * cos(angle), size * sin(angle), 0);
      glm::vec2 projected = projectTo2D(pointOnCircle);
      float dist = glm::length(screenPos - projected);
      if (dist < minDistance) {
        minDistance = dist;
        closestAxis = GizmoType::RotateZ;
      }
    }

    // Si on est suffisamment proche du cercle le plus proche, on le retourne
    if (minDistance < threshold) {
      return closestAxis;
    }

    break;
  }

  case GizmoMode::Scale: {
    // ✅ CORRECTION : Tester TOUS les cubes et retourner le PLUS PROCHE
    float minDistance = std::numeric_limits<float>::max();
    GizmoType closestAxis = GizmoType::None;

    // Cube X
    glm::vec2 cubeXPos = projectTo2D(gizmoPos + glm::vec3(size, 0, 0));
    float distX = glm::length(screenPos - cubeXPos);
    if (distX < minDistance) {
      minDistance = distX;
      closestAxis = GizmoType::ScaleX;
    }

    // Cube Y
    glm::vec2 cubeYPos = projectTo2D(gizmoPos + glm::vec3(0, size, 0));
    float distY = glm::length(screenPos - cubeYPos);
    if (distY < minDistance) {
      minDistance = distY;
      closestAxis = GizmoType::ScaleY;
    }

    // Cube Z
    glm::vec2 cubeZPos = projectTo2D(gizmoPos + glm::vec3(0, 0, size));
    float distZ = glm::length(screenPos - cubeZPos);
    if (distZ < minDistance) {
      minDistance = distZ;
      closestAxis = GizmoType::ScaleZ;
    }

    // Retourner l'axe le plus proche SI il est dans le threshold
    if (minDistance < threshold) {
      return closestAxis;
    }
    break;
  }
  }

  return GizmoType::None;
}

void Gizmo::drawArrow(const glm::vec3& start, const glm::vec3& end, const ofColor& color, float thickness) {
  ofPushStyle();
  ofSetColor(color);
  ofSetLineWidth(thickness);

  // Ligne principale (tige de la flèche)
  ofDrawLine(start.x, start.y, start.z, end.x, end.y, end.z);

  // ✅ Pointe de la flèche (cône 3D avec ofConePrimitive)
  glm::vec3 direction = glm::normalize(end - start);
  float coneHeight = kGizmoArrowSize;
  float coneRadius = kGizmoArrowSize * 0.5f; // Rayon proportionnel

  ofFill();

  // Position et orientation du cône
  ofPushMatrix();
  ofTranslate(end.x, end.y, end.z);

  // Calculer la rotation pour orienter le cône dans la direction de la flèche
  // Le cône par défaut de ofConePrimitive pointe vers +Y
  glm::vec3 defaultDir(0, -1, 0);
  glm::vec3 axis = glm::cross(defaultDir, direction);
  float angle = glm::degrees(acos(glm::clamp(glm::dot(defaultDir, direction), -1.0f, 1.0f)));

  if (glm::length(axis) > 0.0001f) {
    ofRotateDeg(angle, axis.x, axis.y, axis.z);
  }

  // ✅ Translater pour que la BASE du cône soit à l'origine (bout de la flèche)
  // Le cône pointe vers +Y, donc la base est à -Y
  ofTranslate(0, coneHeight * 0.5f, 0);

  // Créer et dessiner le cône avec ofConePrimitive
  ofConePrimitive cone;
  cone.set(coneRadius, coneHeight, 12, 3, 2);
  cone.draw();

  ofPopMatrix();
  ofPopStyle();
}

void Gizmo::drawArrow2D(const glm::vec2& start, const glm::vec2& end, const ofColor& color, float thickness) {
  ofPushStyle();
  ofSetColor(color);
  ofSetLineWidth(thickness);

  // Ligne principale (2D)
  ofDrawLine(start.x, start.y, end.x, end.y);

  // Pointe de la flèche (triangle)
  glm::vec2 direction = glm::normalize(end - start);
  glm::vec2 arrowTip = end;
  float arrowSize = kGizmoArrowSize2D; // Augmenté pour être plus visible

  ofFill();
  glm::vec2 perp(-direction.y, direction.x); // Vecteur perpendiculaire 2D

  // Calculer les 3 points du triangle en 2D
  // Réduire le recul de la base (0.7 au lieu de 1.0) pour que la flèche dépasse plus
  glm::vec2 p1 = arrowTip - direction * (arrowSize * 0.7f) + perp * (arrowSize * 0.4f);
  glm::vec2 p2 = arrowTip - direction * (arrowSize * 0.7f) - perp * (arrowSize * 0.4f);

  // Dessiner le triangle
  ofDrawTriangle(arrowTip.x, arrowTip.y, p1.x, p1.y, p2.x, p2.y);

  ofPopStyle();
}

void Gizmo::drawCircle(const glm::vec3& center, const glm::vec3& normal, float radius, const ofColor& color) {
  ofPushStyle();
  ofSetColor(color);
  ofNoFill();
  ofSetLineWidth(kGizmoLineWidth);

  ofPushMatrix();
  ofTranslate(center.x, center.y, center.z);

  // Dessiner un cercle (simplifié en 2D pour l'instant)
  // Pour une vraie 3D, il faudrait orienter le cercle selon la normale
  if (normal.x > 0.5f) {
    // Cercle dans le plan YZ (rotation autour de X)
    ofRotateXDeg(90);
  } else if (normal.y > 0.5f) {
    // Cercle dans le plan XZ (rotation autour de Y)
    ofRotateYDeg(90);
  }
  // Sinon, cercle dans le plan XY (rotation autour de Z)

  ofDrawCircle(0, 0, radius);

  ofPopMatrix();
  ofPopStyle();
}

void Gizmo::drawCube(const glm::vec3& position, float size, const ofColor& color) {
  ofPushStyle();
  ofSetColor(color);
  ofFill();

  // Dessiner un cube 3D
  ofPushMatrix();
  ofTranslate(position.x, position.y, position.z);
  ofDrawBox(size);
  ofPopMatrix();

  ofPopStyle();
}

} // namespace tools
