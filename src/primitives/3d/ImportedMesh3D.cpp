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
#include "render/Renderer.h"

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

  // ========== RENDU AVEC ÉCLAIRAGE : 3 MODES POSSIBLES ==========
  // Mode 1 : Custom shaders (indépendant de lightingEnabled)
  if (render::g_useCustomShaders && render::g_activeShaderManager) {
    // ========== MODE 1: CUSTOM SHADERS (nouveau) ==========
    // Activer le shader (OF gère les matrices automatiquement)
    render::g_activeShaderManager->begin(glm::mat4(1.0f), glm::mat4(1.0f), glm::mat4(1.0f), glm::vec3(0.0f));

    // Configurer les propriétés du matériau de cet objet
    glm::vec3 baseColor(color_.r / 255.0f, color_.g / 255.0f, color_.b / 255.0f);
    float specular = shininess_ / 128.0f; // Normaliser [0..128] -> [0..1]
    render::g_activeShaderManager->setMaterialUniforms(baseColor, specular, shininess_);

    // Dessiner la géométrie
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

  } else {
    // ========== MODE 3: SANS ÉCLAIRAGE (flat color pour vues ortho) ==========
    ofSetColor(color_);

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
  }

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
