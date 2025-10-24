#include "Sphere3D.h"

#include "of3dGraphics.h"
#include "ofGraphics.h"
#include "ofMaterial.h"
#include "render/Renderer.h"

namespace scene {

Sphere3D::Sphere3D(float radius, int resolution, const std::string& name)
    : Object3D(name), radius_(radius), resolution_(resolution) {
  rebuildGeometry();
}

void Sphere3D::update(float deltaTime) {
  Object3D::update(deltaTime);
}

void Sphere3D::draw() const {
  if (!visible_)
    return;

  ofPushMatrix();
  ofPushStyle();

  // Appliquer la transformation depuis SceneNode
  glm::vec3 pos = getLocalPosition();
  glm::vec3 rot = getLocalRotation(); // En radians
  glm::vec3 scale = getLocalScale();

  ofTranslate(pos);
  ofRotateXDeg(glm::degrees(rot.x));
  ofRotateYDeg(glm::degrees(rot.y));
  ofRotateZDeg(glm::degrees(rot.z));
  ofScale(scale);

  // ========== RENDU AVEC ÉCLAIRAGE : 3 MODES POSSIBLES ==========
  // Mode 1 : Custom shaders (indépendant de lightingEnabled)
  if (render::g_useCustomShaders && render::g_activeShaderManager) {
    // ========== MODE 1: CUSTOM SHADERS (nouveau) ==========
    // DEBUG: Log pour vérifier qu'on passe bien par ici
    static bool firstTime = true;
    if (firstTime) {
      ofLogNotice("Sphere3D") << "✅ Rendu avec CUSTOM SHADERS actif!";
      firstTime = false;
    }

    // Activer le shader (OF gère les matrices automatiquement)
    render::g_activeShaderManager->begin(glm::mat4(1.0f), glm::mat4(1.0f), glm::mat4(1.0f), glm::vec3(0.0f));

    // Configurer les propriétés du matériau de cet objet
    glm::vec3 baseColor(color_.r / 255.0f, color_.g / 255.0f, color_.b / 255.0f);
    float specular = shininess_ / 128.0f; // Normaliser [0..128] -> [0..1]
    render::g_activeShaderManager->setMaterialUniforms(baseColor, specular, shininess_);

    // Dessiner la géométrie
    if (wireframe_) {
      ofNoFill();
      sphere_.drawWireframe();
    } else {
      ofFill();
      sphere_.draw();
    }

    // Désactiver le shader
    render::g_activeShaderManager->end();

  } else if (render::g_lightingActive) {
    // ========== MODE 2: LEGACY ofMaterial + ofLight (ancien) ==========
    ofMaterial mat;
    mat.setDiffuseColor(color_);
    mat.setSpecularColor(specularColor_);
    mat.setShininess(shininess_);
    mat.begin();

    if (wireframe_) {
      ofNoFill();
      sphere_.drawWireframe();
    } else {
      ofFill();
      sphere_.draw();
    }

    mat.end();

  } else {
    // ========== MODE 3: SANS ÉCLAIRAGE (flat color pour vues ortho) ==========
    ofSetColor(color_);

    if (wireframe_) {
      ofNoFill();
      sphere_.drawWireframe();
    } else {
      ofFill();
      sphere_.draw();
    }
  }

  ofPopStyle();
  ofPopMatrix();
}

scene::Bounds3D Sphere3D::boundsLocal() const {
  float r = radius_;
  return scene::Bounds3D::fromCenterSize(glm::vec3(0.0f), glm::vec3(r * 2, r * 2, r * 2));
}

void Sphere3D::setRadius(float radius) {
  radius_ = radius;
  rebuildGeometry();
}

void Sphere3D::setResolution(int resolution) {
  resolution_ = resolution;
  rebuildGeometry();
}

void Sphere3D::rebuildGeometry() {
  sphere_.setRadius(radius_);
  sphere_.setResolution(resolution_);
}

} // namespace scene
