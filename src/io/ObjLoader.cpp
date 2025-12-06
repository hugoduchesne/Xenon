/**
 * @file ObjLoader.cpp
 * @brief Implementation of 3D model loader
 * @date 2025-01-17
 */

#include "ObjLoader.h"

#include "ofLog.h"
#include "ofxAssimpModelLoader.h"

namespace io {

std::vector<render::MeshData> ObjLoader::loadFromFile(const std::string& path, const LoadSettings& settings) {
  std::vector<render::MeshData> result;

  // 1. Load with ofxAssimpModelLoader
  ofxAssimpModelLoader loader;

  // Configure Assimp import flags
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

  // Load the model
  if (!loader.loadModel(path, flags)) {
    ofLogError("ObjLoader") << "Failed to load: " << path;
    return result;
  }

  ofLogNotice("ObjLoader") << "Model loaded: " << path;
  ofLogNotice("ObjLoader") << "   Mesh count: " << loader.getNumMeshes();

  // 2. Extract each mesh
  for (int i = 0; i < loader.getNumMeshes(); ++i) {
    ofMesh ofMeshData = loader.getMesh(i);

    render::MeshData meshData;

    // Mesh name (or auto-generated)
    meshData.name = "Mesh_" + std::to_string(i);

    // Copy vertices
    const auto& ofVertices = ofMeshData.getVertices();
    meshData.vertices.reserve(ofVertices.size());
    for (const auto& v : ofVertices) {
      meshData.vertices.push_back(glm::vec3(v.x, v.y, v.z));
    }

    // Copy normals
    const auto& ofNormals = ofMeshData.getNormals();
    if (!ofNormals.empty()) {
      meshData.normals.reserve(ofNormals.size());
      for (const auto& n : ofNormals) {
        meshData.normals.push_back(glm::vec3(n.x, n.y, n.z));
      }
    }

    // Copy UVs
    const auto& ofTexCoords = ofMeshData.getTexCoords();
    if (!ofTexCoords.empty()) {
      meshData.uvs.reserve(ofTexCoords.size());
      for (const auto& uv : ofTexCoords) {
        meshData.uvs.push_back(glm::vec2(uv.x, uv.y));
      }
    }

    // Copy indices
    const auto& ofIndices = ofMeshData.getIndices();
    meshData.indices.reserve(ofIndices.size());
    for (const auto& idx : ofIndices) {
      meshData.indices.push_back(static_cast<uint32_t>(idx));
    }

    ofLogNotice("ObjLoader") << "   Mesh " << i << ": " << meshData.vertices.size() << " vertices, "
                             << (meshData.indices.size() / 3) << " triangles";

    result.push_back(std::move(meshData));
  }

  // 3. Apply transformations (scale, recentering, etc.)
  applyTransformations(result, settings);

  ofLogNotice("ObjLoader") << "Import complete: " << result.size() << " mesh(es)";

  return result;
}

void ObjLoader::applyTransformations(std::vector<render::MeshData>& meshes, const LoadSettings& settings) {
  // Calculate global bounding box for recentering and normalization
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

  // Calculate normalization scale if requested
  float normalizeScale = 1.0f;
  if (settings.normalizeToSize > 0.0f && maxDimension > 0.0f) {
    normalizeScale = settings.normalizeToSize / maxDimension;
    ofLogNotice("ObjLoader") << "Normalization: " << maxDimension << " -> " << settings.normalizeToSize
                             << " units (scale: " << normalizeScale << "x)";
  }

  // Apply transformations on each mesh
  for (auto& mesh : meshes) {
    // 1. Scaling (unitScale + normalizeScale combined)
    float combinedScale = settings.unitScale * normalizeScale;
    if (combinedScale != 1.0f) {
      scaleMesh(mesh, combinedScale);
    }

    // 2. Recentering
    if (settings.recenterPivot) {
      glm::vec3 offset = -globalCenter * combinedScale;
      for (auto& v : mesh.vertices) {
        v += offset;
      }
    }

    // 3. Flip Z (coordinate conversion)
    if (settings.flipZ) {
      for (auto& v : mesh.vertices) {
        v.z = -v.z;
      }
      for (auto& n : mesh.normals) {
        n.z = -n.z;
      }
    }

    // 4. Flip normals
    if (settings.flipNormals) {
      for (auto& n : mesh.normals) {
        n = -n;
      }
    }

    // Recalculate bounds after transformations
    mesh.computeBounds();
  }

  if (settings.recenterPivot) {
    ofLogVerbose("ObjLoader") << "Model recentered at: (0, 0, 0)";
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
