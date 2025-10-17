/**
 * @file ImportedMesh3D.cpp
 * @brief Implémentation de l'objet 3D importé
 * @date 2025-01-17
 */

#include "ImportedMesh3D.h"

#include "io/ObjLoader.h"
#include "of3dPrimitives.h"
#include "ofGraphics.h"
#include "ofLog.h"
#include "ofMaterial.h"

namespace scene {

ImportedMesh3D::ImportedMesh3D(const std::string& name) : Object3D(name) {}

bool ImportedMesh3D::loadFromFile(const std::string& path) {
  // Charger via ObjLoader avec settings par défaut
  io::LoadSettings settings;
  settings.triangulate = true;
  settings.generateNormals = true;
  settings.unitScale = 1.0f;     // 1 unité = 1 cm
  settings.recenterPivot = true; // Centrer à l'origine

  meshes_ = io::ObjLoader::loadFromFile(path, settings);

  if (meshes_.empty()) {
    ofLogError("ImportedMesh3D") << "Échec du chargement: " << path;
    return false;
  }

  ofLogNotice("ImportedMesh3D") << "✅ Modèle chargé: " << path << " (" << meshes_.size() << " mesh(es))";

  // Générer les VBO meshes
  rebuildVBOs();

  return true;
}

void ImportedMesh3D::loadFromMeshData(const std::vector<render::MeshData>& meshes) {
  meshes_ = meshes;

  ofLogNotice("ImportedMesh3D") << "✅ Chargé depuis MeshData: " << meshes_.size() << " mesh(es)";

  // Générer les VBO meshes
  rebuildVBOs();
}

void ImportedMesh3D::update(float deltaTime) {
  // Rien à faire pour un mesh statique
}

void ImportedMesh3D::draw() const {
  if (!visible_ || !isLoaded()) {
    return;
  }

  ofPushMatrix();
  ofPushStyle();

  // Appliquer la transformation 3D
  ofMultMatrix(getTransformMatrix());

  // Appliquer le matériau 3D (comme Cube3D et Sphere3D)
  // Toujours utiliser ofMaterial pour cohérence avec les autres primitives
  ofMaterial mat;
  mat.setDiffuseColor(color_);
  mat.setSpecularColor(specularColor_);
  mat.setShininess(shininess_);
  mat.begin();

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

  mat.end();

  ofPopStyle();
  ofPopMatrix();
}

scene::Bounds3D ImportedMesh3D::boundsLocal() const {
  if (meshes_.empty()) {
    return scene::Bounds3D();
  }

  // Calculer bounding box englobante de tous les meshes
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

  ofLogVerbose("ImportedMesh3D") << "🔄 VBO meshes générés: " << vboMeshes_.size();
}

ofMesh ImportedMesh3D::convertToVboMesh(const render::MeshData& meshData) const {
  ofMesh vboMesh;
  vboMesh.setMode(OF_PRIMITIVE_TRIANGLES);

  // Ajouter vertices
  for (const auto& v : meshData.vertices) {
    vboMesh.addVertex(ofVec3f(v.x, v.y, v.z));
  }

  // Ajouter normales
  if (meshData.hasNormals()) {
    for (const auto& n : meshData.normals) {
      vboMesh.addNormal(ofVec3f(n.x, n.y, n.z));
    }
  }

  // Ajouter UV
  if (meshData.hasUVs()) {
    for (const auto& uv : meshData.uvs) {
      vboMesh.addTexCoord(ofVec2f(uv.x, uv.y));
    }
  }

  // Ajouter indices
  for (const auto& idx : meshData.indices) {
    vboMesh.addIndex(static_cast<ofIndexType>(idx));
  }

  return vboMesh;
}

} // namespace scene
