/**
 * @file EditorActions.h
 * @brief High-level editor actions (extracted from Application)
 * @date 2025-01-18
 */

#pragma once

#include "History.h"
#include "core/EventSystem.h"
#include "core/InputManager.h"
#include "scene/CameraManager.h"
#include "scene/GroupManager.h"
#include "scene/SceneManager.h"
#include "scene/SelectionManager.h"
#include "tools/ToolManager.h"
#include "ui/UIManager.h"

#include <glm/glm.hpp>

/**
 * @class EditorActions
 * @brief Centralized editor actions and business logic
 *
 * @details Responsibilities:
 * - Delete selected objects
 * - Undo/Redo operations
 * - Group/Ungroup objects
 * - Focus camera on selection
 * - Tool selection (Select, Translate, Rotate, Scale)
 * - Input action dispatching
 *
 * @note This class does NOT own the managers, only references them
 */
class EditorActions {
public:
  /**
   * @brief Constructor with dependencies
   */
  EditorActions(scene::SceneManager& sceneManager,
                scene::SelectionManager& selectionManager,
                scene::GroupManager& groupManager,
                tools::ToolManager& toolManager,
                scene::CameraManager& cameraManager,
                editor::History& history,
                ui::UIManager& uiManager,
                int& activeViewportCameraIndex);

  // === High-level actions ===

  /**
   * @brief Delete all selected objects via undo/redo command
   */
  void deleteSelection();

  /**
   * @brief Undo last action
   * @post PropertiesPanel updated to reflect new state
   */
  void undoLastAction();

  /**
   * @brief Redo last undone action
   * @post PropertiesPanel updated to reflect new state
   */
  void redoLastAction();

  /**
   * @brief Group selected objects (requires >= 2 objects)
   */
  void groupSelection();

  /**
   * @brief Ungroup selected group (requires 1 GroupNode selected)
   */
  void ungroupSelection();

  /**
   * @brief Focus active camera on selected objects
   * @details Calculates bounding box and positions camera to frame selection
   */
  void focusOnSelection();

  /**
   * @brief Activate a tool by name
   * @param toolName Tool name ("Select", "Translate", "Rotate", "Scale")
   */
  void activateTool(const std::string& toolName);

  // === Input action dispatcher ===

  /**
   * @brief Handle input action from event system
   * @param action Input action (Delete, Undo, Redo, Group, Focus, etc.)
   * @param worldPos Mouse position in world coordinates
   * @param screenPos Mouse position in screen coordinates
   */
  void handleInputAction(const core::InputAction& action,
                         const glm::vec2& worldPos,
                         const glm::vec2& screenPos);

private:
  // Dependencies (references, not owned)
  scene::SceneManager& sceneManager_;
  scene::SelectionManager& selectionManager_;
  scene::GroupManager& groupManager_;
  tools::ToolManager& toolManager_;
  scene::CameraManager& cameraManager_;
  editor::History& history_;
  ui::UIManager& uiManager_;
  int& activeViewportCameraIndex_;

  // Helper: Handle primary select action (mouse down/up)
  void handlePrimarySelectAction(const core::InputAction& action,
                                  const glm::vec2& worldPos,
                                  const glm::vec2& screenPos);

  // Helper: Update PropertiesPanel after undo/redo
  void updatePropertiesPanel();
};
