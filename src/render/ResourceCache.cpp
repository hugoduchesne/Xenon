/**
 * @file ResourceCache.cpp
 * @brief Implémentation de ResourceCache
 * @date 2025-01-17
 */

#include "ResourceCache.h"

#include "io/ObjLoader.h"
#include "ofLog.h"

namespace render {

std::shared_ptr<Texture> ResourceCache::loadTexture(const std::string& path) {
  // 1. Vérifier si déjà en cache (CACHE HIT)
  auto it = textures_.find(path);
  if (it != textures_.end()) {
    ofLogVerbose("ResourceCache") << "♻️ Cache HIT: " << path;
    return it->second;
  }

  // 2. CACHE MISS : charger nouvelle texture
  ofLogNotice("ResourceCache") << "💾 Cache MISS → chargement: " << path;

  auto texture = std::make_shared<Texture>();
  if (!texture->loadFromFile(path)) {
    ofLogError("ResourceCache") << "❌ Échec du chargement de la texture: " << path;
    return nullptr;
  }

  // 3. Stocker dans le cache
  textures_[path] = texture;

  ofLogNotice("ResourceCache") << "✅ Texture ajoutée au cache: " << texture->getName()
                               << " (total: " << textures_.size() << ")";

  return texture;
}

std::shared_ptr<Texture> ResourceCache::getTexture(const std::string& path) const {
  auto it = textures_.find(path);
  if (it != textures_.end()) {
    return it->second;
  }
  return nullptr;
}

std::vector<std::shared_ptr<Texture>> ResourceCache::getAllTextures() const {
  std::vector<std::shared_ptr<Texture>> result;
  result.reserve(textures_.size());

  for (const auto& [path, texture] : textures_) {
    result.push_back(texture);
  }

  return result;
}

bool ResourceCache::hasTexture(const std::string& path) const {
  return textures_.find(path) != textures_.end();
}

void ResourceCache::clear() {
  ofLogNotice("ResourceCache") << "🗑️ Vidage du cache (" << textures_.size() << " textures)";
  textures_.clear();
}

bool ResourceCache::removeTexture(const std::string& path) {
  auto it = textures_.find(path);
  if (it != textures_.end()) {
    ofLogNotice("ResourceCache") << "🗑️ Retrait du cache: " << it->second->getName();
    textures_.erase(it);
    return true;
  }
  return false;
}

// === Modèles 3D ===

std::shared_ptr<std::vector<MeshData>> ResourceCache::loadModel(const std::string& path) {
  // 1. Vérifier si déjà en cache (CACHE HIT)
  auto it = models_.find(path);
  if (it != models_.end()) {
    ofLogVerbose("ResourceCache") << "♻️ Cache HIT (model): " << path;
    return it->second;
  }

  // 2. CACHE MISS : charger nouveau modèle
  ofLogNotice("ResourceCache") << "💾 Cache MISS (model) → chargement: " << path;

  io::LoadSettings settings;
  settings.triangulate = true;
  settings.generateNormals = true;
  settings.unitScale = 1.0f;
  settings.recenterPivot = true;
  settings.normalizeToSize = 80.0f; // Normaliser à 80 unités (cohérent avec primitives)

  std::vector<MeshData> meshes = io::ObjLoader::loadFromFile(path, settings);

  if (meshes.empty()) {
    ofLogError("ResourceCache") << "❌ Échec du chargement du modèle: " << path;
    return nullptr;
  }

  // 3. Stocker dans le cache
  auto model = std::make_shared<std::vector<MeshData>>(std::move(meshes));
  models_[path] = model;

  ofLogNotice("ResourceCache") << "✅ Modèle ajouté au cache: " << path << " (" << model->size()
                               << " mesh(es), total: " << models_.size() << " modèles)";

  return model;
}

std::shared_ptr<std::vector<MeshData>> ResourceCache::getModel(const std::string& path) const {
  auto it = models_.find(path);
  if (it != models_.end()) {
    return it->second;
  }
  return nullptr;
}

std::vector<std::pair<std::string, std::shared_ptr<std::vector<MeshData>>>>
ResourceCache::getAllModels() const {
  std::vector<std::pair<std::string, std::shared_ptr<std::vector<MeshData>>>> result;
  result.reserve(models_.size());

  for (const auto& [path, model] : models_) {
    result.emplace_back(path, model);
  }

  return result;
}

bool ResourceCache::hasModel(const std::string& path) const {
  return models_.find(path) != models_.end();
}

bool ResourceCache::removeModel(const std::string& path) {
  auto it = models_.find(path);
  if (it != models_.end()) {
    ofLogNotice("ResourceCache") << "🗑️ Retrait du cache (model): " << path;
    models_.erase(it);
    return true;
  }
  return false;
}

bool ResourceCache::addTexture(const std::string& key, std::shared_ptr<Texture> texture) {
  if (!texture) return false;
  if (textures_.find(key) != textures_.end()) {
    return false;
  }
  textures_[key] = texture;
  ofLogNotice("ResourceCache") << "✅ Texture ajoutée au cache (procedural): " << key;
  return true;
}

} // namespace render
