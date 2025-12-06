/**
 * @file ImportedMesh3D.cpp
 * @brief Implementation of imported 3D mesh object
 */

#include "ImportedMesh3D.h"

#include "of3dGraphics.h"
#include "ofGraphics.h"
#include "ofLog.h"
#include "render/Renderer.h" // Pour g_activeShader

namespace scene {

ImportedMesh3D::ImportedMesh3D(const std::string& name) : Object3D(name) {}

bool ImportedMesh3D::loadFromFile(const std::string& filePath) {
  // Implementation in MeshLoader
  return false;
}

void ImportedMesh3D::loadFromMeshData(const std::vector<render::MeshData>& meshData) {
  if (meshData.empty()) {
    ofLogError("ImportedMesh3D") << "Empty mesh data";
    return;
  }

  meshes_ = meshData;
  rebuildVBOs();

  ofLogNotice("ImportedMesh3D") << "Loaded " << meshes_.size() << " meshes";
}

void ImportedMesh3D::update(float deltaTime) {
  Object3D::update(deltaTime);
}

void ImportedMesh3D::draw() const {
  if (!visible_ || !isLoaded()) {
    return;
  }

  ofPushMatrix();
  ofPushStyle();

  // Apply 3D transformation
  ofMultMatrix(getTransformMatrix());

  // ✅ OPTIMISATION : Utiliser le shader global si disponible
  if (render::g_activeShader) {
    // Mode Custom Shader : Envoyer les uniformes de matériau
    glm::vec3 baseColor = glm::vec3(color_.r / 255.0f, color_.g / 255.0f, color_.b / 255.0f);
    float specular = specularColor_.getBrightness() / 255.0f;
    
    render::g_activeShader->setMaterialUniforms(baseColor, specular, shininess_);
  } else {
    // Mode sans shader : Juste la couleur
    ofSetColor(color_);
  }

  if (wireframe_) {
    ofNoFill();
    for (const auto& vboMesh : vboMeshes_) {
      vboMesh.drawWireframe();
    }
  } else {
    ofFill();
    for (const auto& vboMesh : vboMeshes_) {
      vboMesh.draw();
    }
  }

  ofPopStyle();
  ofPopMatrix();
}

scene::Bounds3D ImportedMesh3D::boundsLocal() const {
  if (meshes_.empty()) {
    return scene::Bounds3D();
  }

  // Calculate bounding box encompassing all meshes
  glm::vec3 globalMin(FLT_MAX);
  glm::vec3 globalMax(-FLT_MAX);

  for (const auto& mesh : meshes_) {
    globalMin = glm::min(globalMin, mesh.min);
    globalMax = glm::max(globalMax, mesh.max);
  }

  scene::Bounds3D bounds;
  bounds.min = globalMin;
  bounds.max = globalMax;

  return bounds;
}

void ImportedMesh3D::rebuildVBOs() {
  vboMeshes_.clear();
  vboMeshes_.reserve(meshes_.size());

  for (const auto& meshData : meshes_) {
    vboMeshes_.push_back(convertToVboMesh(meshData));
  }

  ofLogVerbose("ImportedMesh3D") << "VBO meshes generated: " << vboMeshes_.size();
}

ofMesh ImportedMesh3D::convertToVboMesh(const render::MeshData& meshData) const {
  ofMesh vboMesh;
  vboMesh.setMode(OF_PRIMITIVE_TRIANGLES);

  // Add vertices
  for (const auto& v : meshData.vertices) {
    vboMesh.addVertex(ofVec3f(v.x, v.y, v.z));
  }

  // Add normals
  if (meshData.hasNormals()) {
    for (const auto& n : meshData.normals) {
      vboMesh.addNormal(ofVec3f(n.x, n.y, n.z));
    }
  }

  // Add UVs
  if (meshData.hasUVs()) {
    for (const auto& uv : meshData.uvs) {
      vboMesh.addTexCoord(ofVec2f(uv.x, uv.y));
    }
  }

  // Add indices
  for (const auto& idx : meshData.indices) {
    vboMesh.addIndex(static_cast<ofIndexType>(idx));
  }

  return vboMesh;
}

} // namespace scene
