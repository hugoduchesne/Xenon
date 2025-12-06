/**
 * @file SceneGraph.h
 * @brief Scene graph - Object collection management
 */

#pragma once

#include "../SceneObject.h"
#include <memory>
#include <vector>

namespace scene {

/**
 * @class SceneGraph
 * @brief Manages the collection of scene objects (storage + lifecycle)
 *
 * @details Responsibilities:
 * - Object lifecycle (add/remove/clear)
 * - Object storage (vector ownership)
 * - Object access and filtering
 * - Index management
 *
 * @note Single Responsibility: Object collection management only
 */
class SceneGraph {
public:
  SceneGraph() = default;
  ~SceneGraph() = default;

  // Prevent copying
  SceneGraph(const SceneGraph&) = delete;
  SceneGraph& operator=(const SceneGraph&) = delete;

  // Allow moving
  SceneGraph(SceneGraph&&) = default;
  SceneGraph& operator=(SceneGraph&&) = default;

  /**
   * @brief Creates and adds an object of type T
   * @tparam T Object type (must derive from SceneObject)
   * @tparam Args Constructor argument types
   * @param args Arguments forwarded to T's constructor
   * @return Non-owning pointer to the created object
   */
  template <typename T, typename... Args>
  T* addObject(Args&&... args);

  /**
   * @brief Adds an existing object
   * @param object Ownership transferred via unique_ptr
   * @return Non-owning pointer to the added object
   * @pre object != nullptr
   * @post SceneGraph owns the object
   */
  SceneObject* addObject(std::unique_ptr<SceneObject> object);

  /**
   * @brief Removes an object by index
   * @param index Index in objects_ vector
   * @pre index >= 0 && index < size()
   * @post Object is destroyed
   */
  void removeObject(int index);

  /**
   * @brief Removes an object by pointer
   * @param object Pointer to object to remove
   * @complexity O(n) linear search
   */
  void removeObject(SceneObject* object);

  /**
   * @brief Extracts an object (removes without destroying)
   * @param obj Pointer to object to extract
   * @return unique_ptr to extracted object (nullptr if not found)
   * @post Object is removed from graph but not destroyed
   * @note Useful for moving objects to groups
   */
  std::unique_ptr<SceneObject> extractObject(SceneObject* obj);

  /**
   * @brief Removes all objects
   * @post size() == 0
   */
  void clear();

  /**
   * @brief Gets all objects (mutable)
   * @return Reference to objects vector
   */
  std::vector<std::unique_ptr<SceneObject>>& getObjects() {
    return objects_;
  }

  /**
   * @brief Gets all objects (const)
   * @return Const reference to objects vector
   */
  const std::vector<std::unique_ptr<SceneObject>>& getObjects() const {
    return objects_;
  }

  /**
   * @brief Filters objects by type
   * @tparam T Type to filter for
   * @return Vector of non-owning pointers to objects of type T
   * @complexity O(n) with dynamic_cast for each object
   */
  template <typename T>
  std::vector<T*> getObjectsOfType() const;

  /**
   * @brief Finds the index of an object
   * @param object Pointer to object to find
   * @return Index (-1 if not found)
   * @complexity O(n) linear search
   */
  int findObjectIndex(SceneObject* object) const;

  /**
   * @brief Gets object at index
   * @param index Index in objects_ vector
   * @return Non-owning pointer (nullptr if out of bounds)
   */
  SceneObject* getObjectAt(int index) const;

  /**
   * @brief Gets the number of objects
   * @return Number of objects in the graph
   */
  size_t size() const {
    return objects_.size();
  }

  /**
   * @brief Checks if the graph is empty
   * @return true if no objects
   */
  bool empty() const {
    return objects_.empty();
  }

  /**
   * @brief Updates all objects
   * @param deltaTime Time since last frame (seconds)
   */
  void update(float deltaTime);

  /**
   * @brief Draws all objects
   * @note Assumes proper OpenGL context and transforms are set
   */
  void draw();

private:
  std::vector<std::unique_ptr<SceneObject>> objects_;
};

// Template implementations

template <typename T, typename... Args>
T* SceneGraph::addObject(Args&&... args) {
  auto object = std::make_unique<T>(std::forward<Args>(args)...);
  T* ptr = object.get();
  objects_.push_back(std::move(object));
  return ptr;
}

template <typename T>
std::vector<T*> SceneGraph::getObjectsOfType() const {
  std::vector<T*> result;
  for (const auto& obj : objects_) {
    if (auto* casted = dynamic_cast<T*>(obj.get())) {
      result.push_back(casted);
    }
  }
  return result;
}

} // namespace scene
