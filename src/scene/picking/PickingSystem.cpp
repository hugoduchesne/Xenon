#include "PickingSystem.h"

namespace scene {

int PickingSystem::pickObject2D(const std::vector<std::unique_ptr<SceneObject>>& objects,
                                glm::vec2 worldPoint) {
  // Top-most: iterate backwards
  for (int i = static_cast<int>(objects.size()) - 1; i >= 0; --i) {
    if (objects[i]->hitTest(worldPoint)) {
      return i;
    }
  }
  return -1;
}

int PickingSystem::pickObject3D(const std::vector<std::unique_ptr<SceneObject>>& objects,
                                glm::vec2 screenPoint,
                                const ofCamera& camera) {
  return pickObject3D(objects, screenPoint, camera, ofGetCurrentViewport());
}

int PickingSystem::pickObject3D(const std::vector<std::unique_ptr<SceneObject>>& objects,
                                glm::vec2 screenPoint,
                                const ofCamera& camera,
                                const ofRectangle& viewport) {
  // Top-most: iterate backwards
  for (int i = static_cast<int>(objects.size()) - 1; i >= 0; --i) {
    const auto* obj = objects[i].get();

    // Compute ray
    glm::vec3 nearPoint = camera.screenToWorld(glm::vec3(screenPoint.x, screenPoint.y, 0), viewport);
    glm::vec3 farPoint = camera.screenToWorld(glm::vec3(screenPoint.x, screenPoint.y, 1), viewport);
    glm::vec3 rayDir = glm::normalize(farPoint - nearPoint);
    glm::vec3 rayOrigin = nearPoint;

    if (rayIntersectsObject(obj, rayOrigin, rayDir, camera, viewport)) {
      return i;
    }
  }
  return -1;
}

bool PickingSystem::rayIntersectsObject(const SceneObject* object,
                                        glm::vec3 rayOrigin,
                                        glm::vec3 rayDir,
                                        const ofCamera& camera,
                                        const ofRectangle& viewport) {
  // Dispatch based on object type
  if (const auto* obj2D = dynamic_cast<const Object2D*>(object)) {
    // Object2D: Calculate ray-plane intersection with the object's Z-plane
    glm::vec3 objPos = obj2D->getLocalPosition();
    float planeZ = objPos.z;

    // Check if ray intersects the plane Z = planeZ
    if (std::abs(rayDir.z) > 0.0001f) {
      float t = (planeZ - rayOrigin.z) / rayDir.z;
      if (t > 0) {
        // Calculate intersection point in world space
        glm::vec3 intersection = rayOrigin + t * rayDir;
        glm::vec2 worldPoint = glm::vec2(intersection.x, intersection.y);
        
        // Use 2D hit test with the intersection point
        return obj2D->hitTest(worldPoint);
      }
    }
    return false;
  }

  if (const auto* groupNode = dynamic_cast<const GroupNode*>(object)) {
    // GroupNode: Use ray-box intersection
    return groupNode->hitTestRay(rayOrigin, rayDir);
  }

  if (const auto* obj3D = dynamic_cast<const Object3D*>(object)) {
    // Object3D: Use ray-box intersection
    return obj3D->hitTestRay(rayOrigin, rayDir);
  }

  // Fallback: Project ray onto object's Z-plane and use 2D hit test
  glm::vec3 objPos = object->getLocalPosition();
  float planeZ = objPos.z;

  if (std::abs(rayDir.z) > 0.0001f) {
    float t = (planeZ - rayOrigin.z) / rayDir.z;
    if (t > 0) {
      glm::vec3 intersection = rayOrigin + t * rayDir;
      glm::vec2 worldPoint = glm::vec2(intersection.x, intersection.y);
      return object->hitTest(worldPoint);
    }
  }

  return false;
}

} // namespace scene
