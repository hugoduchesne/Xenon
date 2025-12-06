/**
 * @file SceneGraphPanel.h
 * @brief Panel displaying the hierarchical scene graph
 *
 * @warning ⚠️ STATUS: INACTIVE - Disabled in UIManager
 * @note Functional and tested code (Type Registry/Polymorphism)
 * @note To activate: Uncomment in UIManager::setupDefaultPanels() line 176-178
 * @see UIManager.cpp line 176
 */

#pragma once

#include "UIManager.h"
#include "scene/SceneManager.h"
#include "scene/SelectionManager.h"

#include <functional>

namespace ui {

// ========== SceneGraphPanel Constants ==========

/// @brief Y offset for panel title (pixels)
constexpr float kSceneGraphTitleOffsetY = 20.0f;

/// @brief Y offset for start of object list (pixels)
constexpr float kSceneGraphListOffsetY = 40.0f;

/// @brief Height of an item in the list (pixels)
constexpr float kSceneGraphItemHeight = 25.0f;

/// @brief Radius of object type icon (pixels)
constexpr float kSceneGraphIconRadius = 4.0f;

/// @brief X offset of icon from left edge (pixels)
constexpr float kSceneGraphIconOffsetX = 15.0f;

/// @brief Y offset of icon from top of item (pixels)
constexpr float kSceneGraphIconOffsetY = 8.0f;

/// @brief X offset of text from left edge (pixels)
constexpr float kSceneGraphTextOffsetX = 30.0f;

/// @brief Y offset of text from top of item (pixels)
constexpr float kSceneGraphTextOffsetY = 12.0f;

/// @brief Horizontal padding for items (pixels)
constexpr float kSceneGraphItemPaddingX = 5.0f;

/// @brief Vertical offset for selection background (pixels)
constexpr float kSceneGraphSelectionOffsetY = -2.0f;

/// @brief X padding for entire panel (pixels)
constexpr float kSceneGraphPanelPaddingX = 10.0f;

/// @brief Y padding for bottom instructions (pixels)
constexpr float kSceneGraphInstructionsOffsetY = 20.0f;

class SceneGraphPanel : public UIPanel {
public:
  SceneGraphPanel(float x, float y, float width, float height);

  void setup() override;
  void update() override;
  void draw() override;

  void setSceneManager(scene::SceneManager* sceneManager);
  void setSelectionManager(scene::SelectionManager* selectionManager);
  void setSelectionCallback(std::function<void(scene::SceneObject*)> callback);

  void refreshSceneGraph();

private:
  scene::SceneManager* sceneManager_;
  scene::SelectionManager* selectionManager_;
  std::function<void(scene::SceneObject*)> selectionCallback_;

  // Objects in the graph
  std::vector<scene::SceneObject*> sceneObjects_;

  // Interface state
  int selectedIndex_;
  bool needsRefresh_;

  // Callbacks
  void onObjectSelected(int index);
  void onObjectDoubleClicked(int index);

  // Utilities
  bool isObjectSelected(scene::SceneObject* obj) const;
};

} // namespace ui
