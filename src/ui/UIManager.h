#pragma once

#include "ofMain.h"
#include "ofxGui.h"

#include <functional>
#include <memory>
#include <unordered_map>
#include <vector>

namespace ui {

// === Base UI Component ===
class UIComponent {
public:
  UIComponent(const std::string& name) : name_(name) {}

  virtual ~UIComponent() = default;

  virtual void setup() = 0;
  virtual void update() = 0;
  virtual void draw() = 0;

  virtual void setVisible(bool visible) {
    visible_ = visible;
  }

  virtual bool isVisible() const {
    return visible_;
  }

  virtual std::string getName() const {
    return name_;
  }

protected:
  std::string name_;
  bool visible_ = true;
};

// === UI Panel System ===
class UIPanel : public UIComponent {
public:
  UIPanel(const std::string& name, float x, float y, float width, float height);

  void setup() override;
  void update() override;
  void draw() override;

  void addComponent(std::shared_ptr<UIComponent> component);
  void removeComponent(const std::string& name);

  void setPosition(float x, float y);
  void setSize(float width, float height);

  ofRectangle getBounds() const {
    return bounds_;
  }

protected:
  ofRectangle bounds_;
  ofxPanel guiPanel_;

private:
  std::string name_;
  std::vector<std::shared_ptr<UIComponent>> components_;
};

// === UI Manager ===
class UIManager {
public:
  UIManager();
  ~UIManager();

  void setup();
  void update();
  void draw();
  void exit();

  // Panel management
  void addPanel(std::shared_ptr<UIPanel> panel);
  void removePanel(const std::string& name);
  UIPanel* getPanel(const std::string& name);

  // Event handling
  void mousePressed(int x, int y, int button);
  void mouseReleased(int x, int y, int button);
  void mouseDragged(int x, int y, int button);
  void keyPressed(int key);

  // Layout management
  void setLayout(const std::string& layoutName);
  void togglePanel(const std::string& panelName);

  // Global UI state
  void setDarkMode(bool dark);
  void setScale(float scale);

private:
  std::unordered_map<std::string, std::shared_ptr<UIPanel>> panels_;
  std::string currentLayout_;
  bool darkMode_ = true;
  float scale_ = 1.0f;

  void setupDefaultPanels();
  void setupDefaultLayout();
};

} // namespace ui