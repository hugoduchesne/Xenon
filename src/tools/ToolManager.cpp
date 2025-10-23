#include "ToolManager.h"

#include "Tool.h"
#include "ofAppGLFWWindow.h"
#include "ofMain.h"

#include <GLFW/glfw3.h>

namespace tools {

// ========== Destructeur (RAII - Lot H) ==========

ToolManager::~ToolManager() {
  // Libérer tous les curseurs GLFW du cache
  for (auto& [type, cursor] : cursorCache_) {
    if (cursor) {
      glfwDestroyCursor(static_cast<GLFWcursor*>(cursor));
    }
  }
  cursorCache_.clear();
}

// ========== Helpers privés (Lot H) ==========

void* ToolManager::getGLFWWindow() const {
  auto* glfwWindow = dynamic_cast<ofAppGLFWWindow*>(ofGetWindowPtr());
  if (glfwWindow) {
    return glfwWindow->getGLFWWindow();
  }
  return nullptr;
}

void ToolManager::setGLFWCursor(CursorType cursorType) {
  void* window = getGLFWWindow();
  if (!window)
    return;

  // Map vers les curseurs GLFW standard
  int glfwCursor = GLFW_ARROW_CURSOR;
  switch (cursorType) {
  case CursorType::Arrow:
    glfwCursor = GLFW_ARROW_CURSOR;
    break;
  case CursorType::Hand:
    glfwCursor = GLFW_HAND_CURSOR;
    break;
  case CursorType::Move:
    glfwCursor = GLFW_RESIZE_ALL_CURSOR;
    break;
  case CursorType::Crosshair:
    glfwCursor = GLFW_CROSSHAIR_CURSOR;
    break;
  case CursorType::ResizeDiagonal:
    glfwCursor = GLFW_RESIZE_NWSE_CURSOR;
    break;
  }

  // Vérifier si le curseur est déjà dans le cache (membre - Lot H)
  if (cursorCache_.find(glfwCursor) == cursorCache_.end()) {
    // Créer et cacher le curseur
    void* cursor = glfwCreateStandardCursor(glfwCursor);
    if (cursor) {
      cursorCache_[glfwCursor] = cursor;
    }
  }

  // Appliquer le curseur
  if (cursorCache_.find(glfwCursor) != cursorCache_.end()) {
    glfwSetCursor(static_cast<GLFWwindow*>(window), static_cast<GLFWcursor*>(cursorCache_[glfwCursor]));
  }
}

// ========== Méthodes publiques ==========

std::string ToolManager::getActiveToolName() const {
  return activeTool_ ? activeTool_->getName() : "";
}

void ToolManager::registerTool(std::unique_ptr<Tool> tool) {
  std::string name = tool->getName();
  tools_[name] = std::move(tool);
}

void ToolManager::setActiveTool(const std::string& toolName) {
  // Désactiver l'outil actuel
  if (activeTool_) {
    activeTool_->isActive_ = false;
    activeTool_->onDeactivate();
  }

  // Activer le nouvel outil
  auto it = tools_.find(toolName);
  if (it != tools_.end()) {
    activeTool_ = it->second.get();
    activeTool_->isActive_ = true;
    activeTool_->onActivate();

    // Appliquer le curseur personnalisé de l'outil via GLFW
    setGLFWCursor(activeTool_->getCursorType());
  } else {
    activeTool_ = nullptr;
    // Restaurer le curseur par défaut
    setGLFWCursor(CursorType::Arrow);
  }
}

Tool* ToolManager::getTool(const std::string& toolName) const {
  auto it = tools_.find(toolName);
  return (it != tools_.end()) ? it->second.get() : nullptr;
}

void ToolManager::setCamera(ofCamera* camera) {
  camera_ = camera;

  // Propager la caméra à tous les outils enregistrés
  for (auto& [name, tool] : tools_) {
    tool->camera_ = camera;
  }
}

void ToolManager::onMouseDown(glm::vec2 screenPos, glm::vec2 worldPos, const core::Modifiers& mods) {
  if (activeTool_) {
    activeTool_->onMouseDown(screenPos, worldPos, mods);
  }
}

void ToolManager::onMouseMove(glm::vec2 worldPos, const core::Modifiers& mods) {
  if (activeTool_) {
    activeTool_->onMouseMove(worldPos, mods);
  }
}

void ToolManager::onMouseUp(glm::vec2 worldPos, const core::Modifiers& mods) {
  if (activeTool_) {
    activeTool_->onMouseUp(worldPos, mods);
  }
}

void ToolManager::onMouseDrag(glm::vec2 screenPos,
                              glm::vec2 worldPos,
                              glm::vec2 delta,
                              const core::Modifiers& mods) {
  if (activeTool_) {
    activeTool_->onMouseDrag(screenPos, worldPos, delta, mods);
  }
}

void ToolManager::onKeyDown(int key, const core::Modifiers& mods) {
  if (activeTool_) {
    activeTool_->onKeyDown(key, mods);
  }
}

void ToolManager::onKeyUp(int key, const core::Modifiers& mods) {
  if (activeTool_) {
    activeTool_->onKeyUp(key, mods);
  }
}

void ToolManager::update(float deltaTime) {
  if (activeTool_) {
    activeTool_->update(deltaTime);
  }
}

void ToolManager::draw() {
  if (activeTool_) {
    activeTool_->draw();
  }
}

} // namespace tools
