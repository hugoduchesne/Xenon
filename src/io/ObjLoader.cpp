/**
 * @file ObjLoader.cpp
 * @brief Implémentation du chargeur de modèles 3D
 * @date 2025-01-17
 */

#include "ObjLoader.h"

#include "ofLog.h"
#include "ofxAssimpModelLoader.h"

namespace io {

std::vector<render::MeshData> ObjLoader::loadFromFile(const std::string& path, const LoadSettings& settings) {
  std::vector<render::MeshData> result;

  // 1. Charger avec ofxAssimpModelLoader
  ofxAssimpModelLoader loader;

  // Configurer les flags d'import Assimp
  unsigned int flags = 0;
  if (settings.triangulate) {
    flags |= aiProcess_Triangulate;
  }
  if (settings.generateNormals) {
    flags |= aiProcess_GenSmoothNormals;
  }
  if (settings.generateTangents) {
    flags |= aiProcess_CalcTangentSpace;
  }

  // Charger le modèle
  if (!loader.loadModel(path, flags)) {
    ofLogError("ObjLoader") << "❌ Échec du chargement: " << path;
    return result;
  }

  ofLogNotice("ObjLoader") << "📦 Modèle chargé: " << path;
  ofLogNotice("ObjLoader") << "   Nombre de meshes: " << loader.getNumMeshes();

  // 2. Extraire chaque mesh
  for (int i = 0; i < loader.getNumMeshes(); ++i) {
    ofMesh ofMeshData = loader.getMesh(i);

    render::MeshData meshData;

    // Nom du mesh (ou généré automatiquement)
    meshData.name = "Mesh_" + std::to_string(i);

    // Copier vertices
    const auto& ofVertices = ofMeshData.getVertices();
    meshData.vertices.reserve(ofVertices.size());
    for (const auto& v : ofVertices) {
      meshData.vertices.push_back(glm::vec3(v.x, v.y, v.z));
    }

    // Copier normales
    const auto& ofNormals = ofMeshData.getNormals();
    if (!ofNormals.empty()) {
      meshData.normals.reserve(ofNormals.size());
      for (const auto& n : ofNormals) {
        meshData.normals.push_back(glm::vec3(n.x, n.y, n.z));
      }
    }

    // Copier UV
    const auto& ofTexCoords = ofMeshData.getTexCoords();
    if (!ofTexCoords.empty()) {
      meshData.uvs.reserve(ofTexCoords.size());
      for (const auto& uv : ofTexCoords) {
        meshData.uvs.push_back(glm::vec2(uv.x, uv.y));
      }
    }

    // Copier indices
    const auto& ofIndices = ofMeshData.getIndices();
    meshData.indices.reserve(ofIndices.size());
    for (const auto& idx : ofIndices) {
      meshData.indices.push_back(static_cast<uint32_t>(idx));
    }

    ofLogNotice("ObjLoader") << "   Mesh " << i << ": " << meshData.vertices.size() << " vertices, "
                             << (meshData.indices.size() / 3) << " triangles";

    result.push_back(std::move(meshData));
  }

  // 3. Appliquer transformations (scale, recentrage, etc.)
  applyTransformations(result, settings);

  ofLogNotice("ObjLoader") << "✅ Import terminé: " << result.size() << " mesh(es)";

  return result;
}

void ObjLoader::applyTransformations(std::vector<render::MeshData>& meshes, const LoadSettings& settings) {
  // Calculer bounding box globale pour recentrage et normalisation
  glm::vec3 globalMin(FLT_MAX);
  glm::vec3 globalMax(-FLT_MAX);

  for (auto& mesh : meshes) {
    mesh.computeBounds();
    globalMin = glm::min(globalMin, mesh.min);
    globalMax = glm::max(globalMax, mesh.max);
  }

  glm::vec3 globalCenter = (globalMin + globalMax) * 0.5f;
  glm::vec3 globalSize = globalMax - globalMin;
  float maxDimension = std::max({globalSize.x, globalSize.y, globalSize.z});

  // Calculer le scale de normalisation si demandé
  float normalizeScale = 1.0f;
  if (settings.normalizeToSize > 0.0f && maxDimension > 0.0f) {
    normalizeScale = settings.normalizeToSize / maxDimension;
    ofLogNotice("ObjLoader") << "🎯 Normalisation: " << maxDimension << " → " << settings.normalizeToSize
                             << " unités (scale: " << normalizeScale << "x)";
  }

  // Appliquer transformations sur chaque mesh
  for (auto& mesh : meshes) {
    // 1. Scaling (unitScale + normalizeScale combinés)
    float combinedScale = settings.unitScale * normalizeScale;
    if (combinedScale != 1.0f) {
      scaleMesh(mesh, combinedScale);
    }

    // 2. Recentrage
    if (settings.recenterPivot) {
      glm::vec3 offset = -globalCenter * combinedScale;
      for (auto& v : mesh.vertices) {
        v += offset;
      }
    }

    // 3. Flip Z (conversion de coordonnées)
    if (settings.flipZ) {
      for (auto& v : mesh.vertices) {
        v.z = -v.z;
      }
      for (auto& n : mesh.normals) {
        n.z = -n.z;
      }
    }

    // 4. Flip normales
    if (settings.flipNormals) {
      for (auto& n : mesh.normals) {
        n = -n;
      }
    }

    // Recalculer bounds après transformations
    mesh.computeBounds();
  }

  if (settings.recenterPivot) {
    ofLogVerbose("ObjLoader") << "🎯 Modèle recentré sur: (0, 0, 0)";
  }
}

void ObjLoader::recenterMesh(render::MeshData& mesh) {
  mesh.computeBounds();
  glm::vec3 center = mesh.getCenter();

  for (auto& v : mesh.vertices) {
    v -= center;
  }

  mesh.computeBounds();
}

void ObjLoader::scaleMesh(render::MeshData& mesh, float scale) {
  for (auto& v : mesh.vertices) {
    v *= scale;
  }
}

} // namespace io
