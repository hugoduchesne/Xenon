/**
 * @file SceneManager.h
 * @brief Central scene coordinator (simplified with composition)
 */

#pragma once

#include "Camera.h"
#include "Light.h"
#include "Object3D.h"
#include "SceneObject.h"
#include "graph/SceneGraph.h"
#include "picking/PickingSystem.h"
#include "ofMain.h"

#include <memory>
#include <unordered_map>
#include <vector>

namespace scene {

/**
 * @class SceneManager
 * @brief Scene coordinator - Orchestrates SceneGraph, PickingSystem, and selection
 *
 * @details Responsibilities (SIMPLIFIED with composition):
 * - Delegates object management to SceneGraph
 * - Delegates picking to PickingSystem
 * - Manages simple selection (index-based, deprecated - use SelectionManager)
 * - Coordinates camera and lighting state
 * - Orchestrates update/draw
 *
 * @note Phase 2 refactoring: Extracted SceneGraph and PickingSystem
 * @note Selection via selectedIndex_ is deprecated, prefer SelectionManager
 */
class SceneManager {
public:
  SceneManager() = default;
  ~SceneManager() = default;

  /**
   * @brief Sets external camera
   * @param camera Pointer to ofCamera (non-null)
   * @note SceneManager does not own the camera
   * @note Accepts ofCamera (base class) for compatibility
   */
  void setCamera(ofCamera* camera) {
    camera_ = camera;
  }

  /**
   * @brief Gets external camera
   * @return Pointer to ofCamera (may be null)
   */
  ofCamera* getCamera() const {
    return camera_;
  }

  /**
   * @brief Creates and adds an object of type T
   * @tparam T Object type (must derive from SceneObject)
   * @tparam Args Constructor argument types
   * @param args Arguments forwarded to T's constructor
   * @return Non-owning pointer to created object
   */
  template <typename T, typename... Args> T* addObject(Args&&... args) {
    return sceneGraph_.addObject<T>(std::forward<Args>(args)...);
  }

  /**
   * @brief Adds existing object
   * @param object Ownership transferred via unique_ptr
   * @return Non-owning pointer to added object
   * @pre object != nullptr
   * @post SceneManager owns object via SceneGraph
   * @note Useful with PrimitiveFactory
   */
  SceneObject* addObject(std::unique_ptr<SceneObject> object);

  /**
   * @brief Removes object by index
   * @param index Index in objects vector
   * @pre index >= 0 && index < getObjects().size()
   * @post Object destroyed, selectedIndex_ updated
   */
  void removeObject(int index);

  /**
   * @brief Removes object by pointer
   * @param object Pointer to object to remove
   * @complexity O(n) linear search
   */
  void removeObject(SceneObject* object);

  /**
   * @brief Extracts object (removes without destroying)
   * @param obj Pointer to object to extract
   * @return unique_ptr to extracted object (nullptr if not found)
   * @post Object removed from scene but not destroyed
   * @note Useful for moving objects to groups
   */
  std::unique_ptr<SceneObject> extractObject(SceneObject* obj);

  /**
   * @brief Removes all objects
   * @post getObjects().empty() == true, selectedIndex_ == -1
   */
  void clearObjects();

  /**
   * @brief Selects object by index
   * @param index Index in objects_ (-1 to deselect)
   * @note Deprecated API, prefer SelectionManager
   */
  void setSelected(int index);

  /**
   * @brief Selects object by pointer
   * @param object Pointer to object to select
   * @complexity O(n) linear search
   */
  void setSelected(SceneObject* object);

  /**
   * @brief Deselects current object
   * @post selectedIndex_ == -1
   */
  void clearSelection();

  /**
   * @brief Gets selected object index
   * @return Index (-1 if no selection)
   */
  int getSelectedIndex() const {
    return selectedIndex_;
  }

  /**
   * @brief Checks if object is selected
   * @return true if selectedIndex_ >= 0
   */
  bool hasSelection() const {
    return selectedIndex_ >= 0;
  }

  /**
   * @brief Gets selected object
   * @return Non-owning pointer (nullptr if no selection)
   */
  SceneObject* getSelectedObject();

  /**
   * @brief Gets selected object (const)
   * @return Non-owning const pointer (nullptr if no selection)
   */
  const SceneObject* getSelectedObject() const;

  // Object access (delegates to SceneGraph)
  std::vector<std::unique_ptr<SceneObject>>& getObjects() {
    return sceneGraph_.getObjects();
  }

  const std::vector<std::unique_ptr<SceneObject>>& getObjects() const {
    return sceneGraph_.getObjects();
  }

  // Type filtering (delegates to SceneGraph)
  template <typename T> std::vector<T*> getObjectsOfType() const {
    return sceneGraph_.getObjectsOfType<T>();
  }

  // Picking (delegates to PickingSystem)
  int pickObject(glm::vec2 worldPoint) const;
  int pickObject3D(glm::vec2 screenPoint) const;

  /**
   * @brief 3D picking with explicit camera and viewport
   * @param screenPoint Screen position (pixels, relative to window)
   * @param camera Camera for ray casting
   * @param viewport Viewport rectangle (for multi-view support)
   * @return Object index (-1 if none)
   */
  int pickObject3D(glm::vec2 screenPoint, const ofCamera& camera, const ofRectangle& viewport) const;

  // Update and rendering
  void update(float deltaTime);
  void draw();
  
  /**
   * @brief Draw only 2D objects
   * @details Used for multi-pass rendering (shader management)
   */
  void draw2D();
  
  /**
   * @brief Draw only 3D objects
   * @details Used for multi-pass rendering (shader management)
   */
  void draw3D();

  // Camera management
  Camera* getActiveCamera() const {
    return activeCamera_;
  }

  void setActiveCamera(Camera* camera) {
    activeCamera_ = camera;
  }

  void setActiveCamera(int index);

  // View/navigation
  glm::vec2 getCameraOffset() const {
    return cameraOffset_;
  }

  void setCameraOffset(const glm::vec2& offset) {
    cameraOffset_ = offset;
  }

  void resetCameraOffset() {
    cameraOffset_ = glm::vec2(0, 0);
  }

  // Lighting
  std::vector<Light*> getLights() const;

  void enableLighting(bool enable) {
    lightingEnabled_ = enable;
  }

  bool isLightingEnabled() const {
    return lightingEnabled_;
  }

private:
  SceneGraph sceneGraph_;           // Object storage (PHASE 2: extracted)
  int selectedIndex_ = -1;          // Simple selection (deprecated)

  // Camera state
  Camera* activeCamera_ = nullptr;  // Active scene camera
  ofCamera* camera_ = nullptr;      // External camera (ofCamera for compatibility)

  // View offset (for infinite navigation)
  glm::vec2 cameraOffset_ = glm::vec2(0, 0);

  // Lighting flag
  bool lightingEnabled_ = false;

  // Utility methods
  void updateObjectIndices();
};

} // namespace scene
