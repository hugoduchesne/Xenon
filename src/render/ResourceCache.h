/**
 * @file ResourceCache.h
 * @brief Global cache for textures and 3D models
 */

#pragma once

#include "MeshData.h"
#include "Texture.h"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace render {

/**
 * @class ResourceCache
 * @brief Centralized manager for graphics resources with deduplication
 *
 * @details Responsibilities:
 * - **Texture caching**: Avoid loading the same file multiple times
 * - **3D model caching**: Automatic mesh deduplication
 * - **Automatic deduplication**: Same path = same shared_ptr
 * - **Memory management**: Automatic cleanup via shared_ptr
 * - **UI listing**: getAllTextures()/getAllModels() for panel display
 *
 * Architecture:
 * - Internal map: path (string) → texture/model (shared_ptr)
 * - O(1) lookup (unordered_map)
 * - Sharing via shared_ptr (multiple objects → one resource)
 *
 * Usage:
 * ```cpp
 * ResourceCache cache;
 *
 * // Textures
 * auto tex1 = cache.loadTexture("wood.png"); // CACHE MISS
 * auto tex2 = cache.loadTexture("wood.png"); // CACHE HIT
 *
 * // 3D Models
 * auto model1 = cache.loadModel("character.obj"); // CACHE MISS
 * auto model2 = cache.loadModel("character.obj"); // CACHE HIT
 * ```
 *
 * @note Thread-safety: NO (use from main thread only)
 * @note Avoid allocations in render loop (pre-load assets)
 */
class ResourceCache {
public:
  /**
   * @brief Default constructor
   */
  ResourceCache() = default;

  /**
   * @brief Loads or retrieves a texture from cache
   * @param path Path to image file (absolute or relative to data/)
   * @return Shared pointer to texture (nullptr if loading failed)
   *
   * @post If path exists in cache: returns existing texture (CACHE HIT)
   * @post If path absent from cache: loads new file (CACHE MISS)
   * @post If loading fails: returns nullptr
   *
   * @details This method is **idempotent**: calling multiple times
   * with the same path always returns the same shared_ptr.
   *
   * @complexity O(1) amortized (unordered_map lookup)
   *
   * @note No allocations if texture already in cache (performance)
   */
  std::shared_ptr<Texture> loadTexture(const std::string& path);

  /**
   * @brief Retrieves an already loaded texture
   * @param path Path to image file
   * @return Shared pointer to texture (nullptr if not found)
   *
   * @details Unlike loadTexture(), this method does NOT load
   * the file if absent. Useful to check if already in cache.
   *
   * @complexity O(1)
   */
  std::shared_ptr<Texture> getTexture(const std::string& path) const;

  /**
   * @brief Lists all loaded textures
   * @return Vector of shared_ptr to all textures in cache
   *
   * @details Useful to display the list of assets in the UI.
   * Order is not guaranteed (unordered_map).
   *
   * @complexity O(n) with n = number of textures
   */
  std::vector<std::shared_ptr<Texture>> getAllTextures() const;

  /**
   * @brief Gets the number of textures in cache
   * @return Number of loaded textures
   *
   * @complexity O(1)
   */
  size_t getTextureCount() const {
    return textures_.size();
  }

  /**
   * @brief Tests if a texture is in cache
   * @param path Path to image file
   * @return true if texture exists in cache, false otherwise
   *
   * @complexity O(1)
   */
  bool hasTexture(const std::string& path) const;

  /**
   * @brief Empties the cache completely
   * @post textures_ is empty, all unreferenced textures are released
   *
   * @details Textures still referenced by scene objects
   * remain valid (shared_ptr) but are no longer in the cache.
   *
   * @complexity O(n) with n = number of textures
   */
  void clear();

  /**
   * @brief Removes a specific texture from the cache
   * @param path Path to image file
   * @return true if texture removed, false if not found
   *
   * @post The texture is no longer in the cache
   * @note Objects still referencing this texture keep their shared_ptr
   *
   * @complexity O(1)
   */
  bool removeTexture(const std::string& path);

  // === 3D Models ===

  /**
   * @brief Loads or retrieves a 3D model from cache
   * @param path Path to 3D file (.obj, .fbx, .dae, etc.)
   * @return Shared pointer to vector of MeshData (nullptr if failed)
   *
   * @post If path exists in cache: returns existing model (CACHE HIT)
   * @post If path absent from cache: loads new file (CACHE MISS)
   * @post If loading fails: returns nullptr
   *
   * @details A model can contain multiple sub-meshes (e.g., Cube + Sphere).
   * The vector contains all the meshes from the file.
   *
   * @complexity O(1) amortized (unordered_map lookup)
   */
  std::shared_ptr<std::vector<MeshData>> loadModel(const std::string& path);

  /**
   * @brief Retrieves an already loaded model
   * @param path Path to 3D file
   * @return Shared pointer to vector of MeshData (nullptr if not found)
   *
   * @complexity O(1)
   */
  std::shared_ptr<std::vector<MeshData>> getModel(const std::string& path) const;

  /**
   * @brief Lists all loaded models
   * @return Vector of pairs (path, meshes)
   *
   * @details Useful to display the list of models in the UI.
   * Order is not guaranteed (unordered_map).
   *
   * @complexity O(n) with n = number of models
   */
  std::vector<std::pair<std::string, std::shared_ptr<std::vector<MeshData>>>> getAllModels() const;

  /**
   * @brief Gets the number of models in cache
   * @return Number of loaded models
   *
   * @complexity O(1)
   */
  size_t getModelCount() const {
    return models_.size();
  }

  /**
   * @brief Tests if a model is in cache
   * @param path Path to 3D file
   * @return true if model exists in cache, false otherwise
   *
   * @complexity O(1)
   */
  bool hasModel(const std::string& path) const;

  /**
   * @brief Removes a specific model from the cache
   * @param path Path to 3D file
   * @return true if model removed, false if not found
   *
   * @post The model is no longer in the cache
   * @note Objects still referencing this model keep their shared_ptr
   *
   * @complexity O(1)
   */
  bool removeModel(const std::string& path);

  /**
   * @brief Adds an already created texture to the cache
   * @param key Key under which to store the texture (must be unique)
   * @param texture Shared texture to add
   * @return true if added, false if key already exists
   *
   * @note Useful for procedurally generated textures (no file)
   */
  bool addTexture(const std::string& key, std::shared_ptr<Texture> texture);

private:
  /**
   * @brief Map associating a file path to a shared texture
   *
   * @details Key = full path (string)
   * Value = shared_ptr to Texture
   *
   * Invariant: All textures in the map are valid (isAllocated())
   */
  std::unordered_map<std::string, std::shared_ptr<Texture>> textures_;

  /**
   * @brief Map associating a file path to a vector of meshes
   *
   * @details Key = full path (string)
   * Value = shared_ptr to vector<MeshData>
   *
   * Invariant: All models in the map are valid (non-empty)
   */
  std::unordered_map<std::string, std::shared_ptr<std::vector<MeshData>>> models_;
};

} // namespace render
