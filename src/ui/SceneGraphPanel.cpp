#include "SceneGraphPanel.h"

namespace ui {

SceneGraphPanel::SceneGraphPanel(float x, float y, float width, float height)
    : UIPanel("Scene Graph", x, y, width, height)
    , sceneManager_(nullptr)
    , selectionManager_(nullptr)
    , selectedIndex_(-1)
    , needsRefresh_(true) {}

void SceneGraphPanel::setup() {
  UIPanel::setup();

  // Configuration de base
  selectedIndex_ = -1;
  needsRefresh_ = true;
}

void SceneGraphPanel::update() {
  UIPanel::update();

  if (needsRefresh_) {
    refreshSceneGraph();
    needsRefresh_ = false;
  }
}

void SceneGraphPanel::draw() {
  if (!visible_)
    return;

  // Dessiner le fond
  ofSetColor(40, 40, 40, 200);
  ofDrawRectangle(bounds_.x, bounds_.y, bounds_.width, bounds_.height);

  // Dessiner la bordure
  ofSetColor(100, 100, 100);
  ofNoFill();
  ofDrawRectangle(bounds_.x, bounds_.y, bounds_.width, bounds_.height);
  ofFill();

  // Titre
  ofSetColor(255, 255, 255);
  ofDrawBitmapString(
      "Scene Objects", bounds_.x + kSceneGraphPanelPaddingX, bounds_.y + kSceneGraphTitleOffsetY);

  // Liste des objets
  float yOffset = kSceneGraphListOffsetY;
  float itemHeight = kSceneGraphItemHeight;

  for (size_t i = 0; i < sceneObjects_.size(); ++i) {
    auto* obj = sceneObjects_[i];
    float itemY = bounds_.y + yOffset + i * itemHeight;

    // Couleur de fond si sélectionné
    if (isObjectSelected(obj)) {
      ofSetColor(60, 100, 150, 150);
      ofDrawRectangle(bounds_.x + kSceneGraphItemPaddingX,
                      itemY + kSceneGraphSelectionOffsetY,
                      bounds_.width - 2 * kSceneGraphItemPaddingX,
                      itemHeight);
    }

    // Icône selon le type (utilise polymorphisme au lieu de dynamic_cast)
    ofSetColor(obj->getTypeColor());
    ofDrawCircle(bounds_.x + kSceneGraphIconOffsetX, itemY + kSceneGraphIconOffsetY, kSceneGraphIconRadius);

    // Nom de l'objet avec type (utilise polymorphisme au lieu de dynamic_cast)
    ofSetColor(255, 255, 255);
    std::string displayName = obj->getName();
    if (displayName.empty()) {
      displayName = "Unnamed";
    }
    displayName += " (" + obj->getTypeIcon() + ")";
    ofDrawBitmapString(displayName, bounds_.x + kSceneGraphTextOffsetX, itemY + kSceneGraphTextOffsetY);
  }

  // Instructions
  ofSetColor(150, 150, 150);
  ofDrawBitmapString("Click to select",
                     bounds_.x + kSceneGraphPanelPaddingX,
                     bounds_.y + bounds_.height - kSceneGraphInstructionsOffsetY);
}

void SceneGraphPanel::setSceneManager(scene::SceneManager* sceneManager) {
  sceneManager_ = sceneManager;
  needsRefresh_ = true;
}

void SceneGraphPanel::setSelectionManager(scene::SelectionManager* selectionManager) {
  selectionManager_ = selectionManager;
}

void SceneGraphPanel::setSelectionCallback(std::function<void(scene::SceneObject*)> callback) {
  selectionCallback_ = callback;
}

void SceneGraphPanel::refreshSceneGraph() {
  sceneObjects_.clear();

  if (sceneManager_) {
    auto& objects = sceneManager_->getObjects();
    for (const auto& obj : objects) {
      sceneObjects_.push_back(obj.get());
    }
  }
}

bool SceneGraphPanel::isObjectSelected(scene::SceneObject* obj) const {
  if (!selectionManager_ || !obj)
    return false;

  auto selectedObjects = selectionManager_->getSelectedObjects();
  return std::find(selectedObjects.begin(), selectedObjects.end(), obj) != selectedObjects.end();
}

void SceneGraphPanel::onObjectSelected(int index) {
  if (index >= 0 && index < static_cast<int>(sceneObjects_.size())) {
    auto* obj = sceneObjects_[index];
    if (selectionCallback_) {
      selectionCallback_(obj);
    }
  }
}

void SceneGraphPanel::onObjectDoubleClicked(int index) {
  // Pour l'instant, même comportement que le clic simple
  onObjectSelected(index);
}

} // namespace ui
