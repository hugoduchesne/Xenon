#include "ToolHelpers.h"

#include "ofGraphics.h"
#include "scene/Object3D.h"

namespace tools {

glm::vec3 getSelectionCenter3D(const scene::SelectionManager& selectionManager) {
  if (!selectionManager.hasSelection()) {
    return glm::vec3(0.0f);
  }

  auto selection = selectionManager.getSelection();
  glm::vec3 center(0.0f);
  int count = 0;

  // Calculer la moyenne des positions 3D
  // Note: Tous les SceneObject ont getLocalPosition() via SceneNode
  for (auto* obj : selection) {
    center += obj->getLocalPosition();
    count++;
  }

  if (count > 0) {
    return center / static_cast<float>(count);
  }

  // Fallback : utiliser le centre de la bounding box 2D
  auto bounds = selectionManager.getSelectionBounds();
  glm::vec2 center2D = bounds.center();
  return glm::vec3(center2D.x, center2D.y, 0.0f);
}

void drawGizmoWithDepthTest(std::function<void()> drawFunction) {
  if (!drawFunction) {
    return;
  }

  ofPushStyle();
  ofDisableDepthTest(); // Gizmo toujours visible devant la géométrie

  drawFunction();

  ofEnableDepthTest(); // Réactiver le depth test
  ofPopStyle();
}

} // namespace tools
