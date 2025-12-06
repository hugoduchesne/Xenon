#include "Sphere3D.h"

#include "of3dGraphics.h"
#include "ofGraphics.h"
#include "render/Renderer.h"  // Pour g_activeShader
#include "render/Texture.h"   // Pour texture support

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

  // Apply transformation from SceneNode
  glm::vec3 pos = getLocalPosition();
  glm::vec3 rot = getLocalRotation();
  glm::vec3 scale = getLocalScale();

  ofTranslate(pos);
  ofRotateXDeg(glm::degrees(rot.x));
  ofRotateYDeg(glm::degrees(rot.y));
  ofRotateZDeg(glm::degrees(rot.z));
  ofScale(scale);

  // ✅ Bind texture if available
  if (hasTexture()) {
    getTexture()->bind();
  }

  // ✅ Utiliser le shader global si disponible
  if (render::g_activeShader) {
    // Mode Custom Shader : Envoyer les uniformes de matériau
    glm::vec3 baseColor = glm::vec3(color_.r / 255.0f, color_.g / 255.0f, color_.b / 255.0f);
    float specular = specularColor_.getBrightness() / 255.0f;
    
    render::g_activeShader->setMaterialUniforms(baseColor, specular, shininess_);
    
    // ✅ Send reflectivity for environment mapping
    render::g_activeShader->setReflectionUniforms(reflectivity_);
  } else {
    // Mode sans shader : Juste la couleur
    ofSetColor(color_);
  }

  if (wireframe_) {
    ofNoFill();
    sphere_.drawWireframe();
  } else {
    ofFill();
    sphere_.draw();
  }

  // ✅ Unbind texture
  if (hasTexture()) {
    getTexture()->unbind();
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

}  // namespace scene
