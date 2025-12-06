/**
 * @file EditorActions.cpp
 * @brief Implementation of high-level editor actions
 */

#include "EditorActions.h"

#include "commands/DeleteObjectCommand.h"
#include "commands/GroupCommand.h"
#include "commands/UngroupCommand.h"
#include "scene/GroupNode.h"
#include "scene/Object3D.h"
#include "tools/SelectTool.h"
#include "ui/PropertiesPanel.h"

EditorActions::EditorActions(scene::SceneManager& sceneManager,
                             scene::SelectionManager& selectionManager,
                             scene::GroupManager& groupManager,
                             tools::ToolManager& toolManager,
                             scene::CameraManager& cameraManager,
                             editor::History& history,
                             ui::UIManager& uiManager,
                             int& activeViewportCameraIndex)
    : sceneManager_(sceneManager)
    , selectionManager_(selectionManager)
    , groupManager_(groupManager)
    , toolManager_(toolManager)
    , cameraManager_(cameraManager)
    , history_(history)
    , uiManager_(uiManager)
    , activeViewportCameraIndex_(activeViewportCameraIndex) {}

// === High-level actions ===

void EditorActions::deleteSelection() {
  std::vector<scene::SceneObject*> toDelete;
  for (auto* obj : selectionManager_.getSelection()) {
    toDelete.push_back(obj);
  }

  if (!toDelete.empty()) {
    auto cmd = std::make_unique<editor::DeleteObjectCommand>(sceneManager_, selectionManager_, toDelete);
    history_.execute(std::move(cmd));
  }
}

void EditorActions::undoLastAction() {
  if (history_.canUndo()) {
    history_.undo();
    updatePropertiesPanel();
  }
}

void EditorActions::redoLastAction() {
  if (history_.canRedo()) {
    history_.redo();
    updatePropertiesPanel();
  }
}

void EditorActions::groupSelection() {
  auto selected = selectionManager_.getSelectedObjects();
  if (selected.size() >= 2) {
    auto cmd =
        std::make_unique<editor::GroupCommand>(groupManager_, sceneManager_, selectionManager_, selected);
    history_.execute(std::move(cmd));
  }
}

void EditorActions::ungroupSelection() {
  auto selected = selectionManager_.getSelectedObjects();
  if (selected.size() == 1) {
    auto* groupNode = dynamic_cast<scene::GroupNode*>(selected[0]);
    if (groupNode) {
      auto cmd =
          std::make_unique<editor::UngroupCommand>(groupManager_, sceneManager_, selectionManager_, groupNode);
      history_.execute(std::move(cmd));
    } else {
      ofLogWarning("EditorActions") << "L'objet sélectionné n'est pas un groupe";
    }
  } else {
    ofLogWarning("EditorActions") << "Sélectionnez un seul groupe pour dégrouper";
  }
}

void EditorActions::focusOnSelection() {
  auto selected = selectionManager_.getSelection();
  if (selected.empty()) {
    ofLogNotice("EditorActions") << "Aucun objet sélectionné, focus annulé";
    return;
  }

  // Calculer bounding box englobante
  scene::Bounds3D bounds;
  for (auto* obj : selected) {
    auto* obj3D = dynamic_cast<scene::Object3D*>(obj);
    if (obj3D) {
      bounds.expandToInclude(obj3D->boundsWorld());
    }
  }

  if (!bounds.isValid()) {
    ofLogWarning("EditorActions") << "Bounds invalides, focus annulé";
    return;
  }

  // Focus la caméra du viewport actif
  scene::Camera* activeCamera = cameraManager_.getCamera(activeViewportCameraIndex_);
  scene::CameraController* activeController = cameraManager_.getController(activeViewportCameraIndex_);

  if (activeCamera && activeController) {
    activeCamera->focusOnBounds(bounds, 1.2f); // 20% padding
    activeController->syncFromCamera();

    ofLogNotice("EditorActions") << "Focus sur " << selected.size() << " objet(s) (caméra "
                                 << activeViewportCameraIndex_ << ")";
  } else {
    ofLogError("EditorActions") << "Pas de caméra active";
  }
}

void EditorActions::activateTool(const std::string& toolName) {
  toolManager_.setActiveTool(toolName);
}

// === Input action dispatcher ===

void EditorActions::handleInputAction(const core::InputAction& action,
                                       const glm::vec2& worldPos,
                                       const glm::vec2& screenPos) {
  switch (action.action) {
  case core::Action::PrimaryAction:
    handlePrimarySelectAction(action, worldPos, screenPos);
    break;

  case core::Action::Delete:
    deleteSelection();
    break;

  case core::Action::Undo:
    undoLastAction();
    break;

  case core::Action::Redo:
    redoLastAction();
    break;

  case core::Action::GroupSelectedObjects:
    groupSelection();
    break;

  case core::Action::UngroupSelectedObjects:
    ungroupSelection();
    break;

  case core::Action::Focus:
    focusOnSelection();
    break;

  case core::Action::ActivateSelectTool:
    if (action.state == core::ButtonState::Down)
      activateTool("Select");
    break;

  case core::Action::ActivateTranslateTool:
    if (action.state == core::ButtonState::Down)
      activateTool("Translate");
    break;

  case core::Action::ActivateRotateTool:
    if (action.state == core::ButtonState::Down)
      activateTool("Rotate");
    break;

  case core::Action::ActivateScaleTool:
    if (action.state == core::ButtonState::Down)
      activateTool("Scale");
    break;

  default:
    break;
  }
}

// === Private helpers ===

void EditorActions::handlePrimarySelectAction(const core::InputAction& action,
                                               const glm::vec2& worldPos,
                                               const glm::vec2& screenPos) {
  if (action.state == core::ButtonState::Down) {
    // Use 3D picking for SelectTool
    if (toolManager_.getActiveToolName() == "Select") {
      auto* selectTool = dynamic_cast<tools::SelectTool*>(toolManager_.getActiveTool());
      if (selectTool) {
        selectTool->onMouseDown3D(screenPos, action.mods);
      } else {
        toolManager_.onMouseDown(screenPos, worldPos, action.mods);
      }
    } else {
      toolManager_.onMouseDown(screenPos, worldPos, action.mods);
    }
  } else if (action.state == core::ButtonState::Up) {
    toolManager_.onMouseUp(worldPos, action.mods);
  }
}

void EditorActions::updatePropertiesPanel() {
  auto* propertiesPanel = dynamic_cast<ui::PropertiesPanel*>(uiManager_.getPanel("Properties"));
  if (propertiesPanel) {
    propertiesPanel->updateProperties();
  }
}
