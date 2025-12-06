/**
 * @file PickingSystem.h
 * @brief Ray-casting and hit-testing system for scene objects
 */

#pragma once

#include "../Object2D.h"
#include "../Object3D.h"
#include "../GroupNode.h"
#include "../SceneObject.h"
#include "ofMain.h"
#include <memory>
#include <vector>

namespace scene {

/**
 * @class PickingSystem
 * @brief Handles ray-casting and object picking (2D + 3D)
 *
 * @details Responsibilities:
 * - 2D picking (world-space hit testing)
 * - 3D picking with ray-casting
 * - Multi-viewport support
 * - Object type-specific hit testing (Object2D, Object3D, GroupNode)
 *
 * @note Single Responsibility: Picking/ray-casting only
 * @note Static utility class (no state)
 */
class PickingSystem {
public:
  /**
   * @brief Picks an object in 2D world space
   * @param objects Vector of scene objects
   * @param worldPoint Point in world coordinates
   * @return Index of picked object (-1 if none)
   * @note Top-most object is picked (iterates backwards)
   */
  static int pickObject2D(const std::vector<std::unique_ptr<SceneObject>>& objects,
                          glm::vec2 worldPoint);

  /**
   * @brief Picks an object in 3D using screen coordinates
   * @param objects Vector of scene objects
   * @param screenPoint Point in screen coordinates (pixels)
   * @param camera Camera for ray-casting
   * @return Index of picked object (-1 if none)
   * @note Uses ofGetCurrentViewport() for viewport
   */
  static int pickObject3D(const std::vector<std::unique_ptr<SceneObject>>& objects,
                          glm::vec2 screenPoint,
                          const ofCamera& camera);

  /**
   * @brief Picks an object in 3D with explicit viewport
   * @param objects Vector of scene objects
   * @param screenPoint Point in screen coordinates (pixels)
   * @param camera Camera for ray-casting
   * @param viewport Viewport rectangle
   * @return Index of picked object (-1 if none)
   * @note Multi-viewport support (for split-screen, etc.)
   */
  static int pickObject3D(const std::vector<std::unique_ptr<SceneObject>>& objects,
                          glm::vec2 screenPoint,
                          const ofCamera& camera,
                          const ofRectangle& viewport);

private:
  /**
   * @brief Tests if a ray intersects an object
   * @param object Object to test
   * @param rayOrigin Ray origin in world space
   * @param rayDir Normalized ray direction
   * @param camera Camera (for projection)
   * @param viewport Viewport rectangle
   * @return true if intersection found
   * @note Dispatches to appropriate hit-test method based on object type
   */
  static bool rayIntersectsObject(const SceneObject* object,
                                  glm::vec3 rayOrigin,
                                  glm::vec3 rayDir,
                                  const ofCamera& camera,
                                  const ofRectangle& viewport);
};

} // namespace scene
