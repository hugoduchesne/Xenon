#include "SelectTool.h"

#include "of3dGraphics.h"
#include "ofGraphics.h"
#include "render/ViewportManager.h"
#include "scene/Object2D.h"

#include <typeinfo>

namespace tools {

SelectTool::SelectTool(scene::SelectionManager& selectionMgr, scene::SceneManager& sceneMgr)
    : Tool("Select"), selectionMgr_(selectionMgr), sceneMgr_(sceneMgr) {}

void SelectTool::onMouseDown(glm::vec2 screenPos, glm::vec2 worldPos, const core::Modifiers& mods) {
  // Tenter de sélectionner un objet au clic
  int pickedIndex = sceneMgr_.pickObject(worldPos);

  if (pickedIndex >= 0) {
    // Objet trouvé - le sélectionner
    auto* obj = sceneMgr_.getObjects()[pickedIndex].get();
    selectionMgr_.select(obj, mods.shift); // Shift = ajout à la sélection
  } else if (!mods.shift) {
    // Aucun objet, désélectionner tout
    selectionMgr_.clearSelection();
  }
}

void SelectTool::onMouseMove(glm::vec2 worldPos, const core::Modifiers& mods) {
  // Rien à faire pour l'instant
}

void SelectTool::onMouseDown3D(glm::vec2 screenPos, const core::Modifiers& mods) {
  // Récupérer le viewport sous la souris pour utiliser sa caméra
  if (!viewportManager_) {
    ofLogError("SelectTool") << "ViewportManager non initialisé !";
    return;
  }

  auto* activeViewport = viewportManager_->getViewportAt(screenPos.x, screenPos.y);
  if (!activeViewport || !activeViewport->camera) {
    ofLogWarning("SelectTool") << "Aucun viewport actif sous la souris";
    return;
  }

  ofLogNotice("SelectTool") << "Picking - screenPos: (" << screenPos.x << ", " << screenPos.y << ")"
                            << " | viewport: " << activeViewport->camera->getName() << " rect: ("
                            << activeViewport->rect.x << ", " << activeViewport->rect.y << ", "
                            << activeViewport->rect.width << "x" << activeViewport->rect.height << ")";

  // PROBLÈME : screenPos est en top-down (Y=0 en haut)
  // Mais ofCamera::screenToWorld() avec viewport OpenGL s'attend à des coordonnées OpenGL (Y=0 en bas)
  // Il faut convertir screenPos.y en OpenGL avant de l'utiliser !

  glm::vec2 screenPosOpenGL = screenPos;
  screenPosOpenGL.y = ofGetWindowHeight() - screenPos.y;

  ofLogNotice("SelectTool") << "  → screenPosOpenGL: (" << screenPosOpenGL.x << ", " << screenPosOpenGL.y
                            << ")";

  // Utiliser la caméra du viewport actif pour le picking (avec coordonnées OpenGL)
  int pickedIndex = sceneMgr_.pickObject3D(screenPosOpenGL, *activeViewport->camera, activeViewport->rect);

  ofLogNotice("SelectTool") << "Picking 3D result - Index: " << pickedIndex;

  if (pickedIndex >= 0) {
    // Objet trouvé - le sélectionner
    auto* obj = sceneMgr_.getObjects()[pickedIndex].get();
    ofLogNotice("SelectTool") << "Objet trouvé : " << obj->getName() << " (type: " << typeid(*obj).name()
                              << ")";
    selectionMgr_.select(obj, mods.shift); // Shift = ajout à la sélection
  } else if (!mods.shift) {
    // Aucun objet, désélectionner tout
    ofLogNotice("SelectTool") << "Aucun objet trouvé, clear selection";
    selectionMgr_.clearSelection();
  }
}

void SelectTool::onMouseUp(glm::vec2 worldPos, const core::Modifiers& mods) {
  // Rien à faire pour l'instant
}

void SelectTool::onMouseDrag(glm::vec2 screenPos,
                             glm::vec2 worldPos,
                             glm::vec2 delta,
                             const core::Modifiers& mods) {
  // L'outil Select ne fait pas de déplacement (utiliser TranslateTool)
}

void SelectTool::draw() {
  // Rien à dessiner pour l'instant (sélection par clic uniquement)
}

} // namespace tools
