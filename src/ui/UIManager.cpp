#include "UIManager.h"

#include "PropertiesPanel.h"
#include "SceneGraphPanel.h"
#include "ToolsPanel.h"

namespace ui {

// === UIPanel Implementation ===
UIPanel::UIPanel(const std::string& name, float x, float y, float width, float height)
    : UIComponent(name), bounds_(x, y, width, height) {
  name_ = name; // Explicit assignment to ensure proper initialization
}

void UIPanel::setup() {
  guiPanel_.setup(name_);
  guiPanel_.setPosition(bounds_.x, bounds_.y);
  // Note: ofxPanel gère sa propre taille, pas besoin de setSize

  for (auto& component : components_) {
    component->setup();
  }
}

void UIPanel::update() {
  if (!visible_)
    return;

  for (auto& component : components_) {
    component->update();
  }
}

void UIPanel::draw() {
  if (!visible_)
    return;

  // ofxPanel dessine tout (fond, titre, contrôles) et gère le drag automatiquement
  guiPanel_.draw();

  // Dessiner les composants supplémentaires
  for (auto& component : components_) {
    component->draw();
  }
}

void UIPanel::addComponent(std::shared_ptr<UIComponent> component) {
  components_.push_back(component);
  if (guiPanel_.getNumControls() > 0) {
    component->setup();
  }
}

void UIPanel::removeComponent(const std::string& name) {
  components_.erase(
      std::remove_if(components_.begin(),
                     components_.end(),
                     [&name](const std::shared_ptr<UIComponent>& comp) { return comp->getName() == name; }),
      components_.end());
}

void UIPanel::setPosition(float x, float y) {
  bounds_.x = x;
  bounds_.y = y;
  guiPanel_.setPosition(x, y);
}

void UIPanel::setSize(float width, float height) {
  bounds_.width = width;
  bounds_.height = height;
  // Note: ofxPanel gère sa propre taille automatiquement
}

// === UIManager Implementation ===
UIManager::UIManager() {}

UIManager::~UIManager() {}

void UIManager::setup() {
  setupDefaultPanels();
  setupDefaultLayout();
}

void UIManager::update() {
  for (auto& [name, panel] : panels_) {
    panel->update();
  }
}

void UIManager::draw() {
  for (auto& [name, panel] : panels_) {
    panel->draw();
  }
}

void UIManager::exit() {
  panels_.clear();
}

void UIManager::addPanel(std::shared_ptr<UIPanel> panel) {
  panels_[panel->getName()] = panel;
  panel->setup();
}

void UIManager::removePanel(const std::string& name) {
  panels_.erase(name);
}

UIPanel* UIManager::getPanel(const std::string& name) {
  auto it = panels_.find(name);
  return (it != panels_.end()) ? it->second.get() : nullptr;
}

void UIManager::mousePressed(int x, int y, int button) {
  // Handle UI interactions
  for (auto& [name, panel] : panels_) {
    if (panel->getBounds().inside(x, y)) {
      // Panel clicked
      break;
    }
  }
}

void UIManager::mouseReleased(int x, int y, int button) {
  // Handle UI interactions
}

void UIManager::mouseDragged(int x, int y, int button) {
  // Handle UI interactions
}

void UIManager::keyPressed(int key) {
  // Handle UI shortcuts
  switch (key) {
  case 'h':
    togglePanel("tools");
    break;
  case 'p':
    togglePanel("properties");
    break;
  case 'g':
    togglePanel("scene_graph");
    break;
  }
}

void UIManager::setLayout(const std::string& layoutName) {
  currentLayout_ = layoutName;
  setupDefaultLayout();
}

void UIManager::togglePanel(const std::string& panelName) {
  auto* panel = getPanel(panelName);
  if (panel) {
    panel->setVisible(!panel->isVisible());
  }
}

void UIManager::setDarkMode(bool dark) {
  darkMode_ = dark;
  // Apply dark mode to all panels
}

void UIManager::setScale(float scale) {
  scale_ = scale;
  // Apply scale to all panels
}

void UIManager::setupDefaultPanels() {
  auto toolsPanel = std::make_shared<ui::ToolsPanel>(10, 10, 200, 400);
  addPanel(toolsPanel);

  auto propertiesPanel = std::make_shared<ui::PropertiesPanel>(220, 10, 250, 400);
  addPanel(propertiesPanel);

  // SceneGraphPanel désactivé pour l'instant
  // auto sceneGraphPanel = std::make_shared<ui::SceneGraphPanel>(10, 420, 460, 200);
  // addPanel(sceneGraphPanel);
}

void UIManager::setupDefaultLayout() {
  // Default layout: tools on left, properties on right, scene graph at bottom
  if (panels_.find("Tools") != panels_.end()) {
    panels_["Tools"]->setPosition(10, 10);
    panels_["Tools"]->setSize(200, 300);
  }

  if (panels_.find("Properties") != panels_.end()) {
    panels_["Properties"]->setPosition(ofGetWidth() - 250, 10);
    panels_["Properties"]->setSize(240, 400);
  }

  if (panels_.find("Scene Graph") != panels_.end()) {
    panels_["Scene Graph"]->setPosition(10, ofGetHeight() - 200);
    panels_["Scene Graph"]->setSize(400, 180);
  }
}

} // namespace ui