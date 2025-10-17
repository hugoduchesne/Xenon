#include "ToolsPanel.h"

namespace ui {

ToolsPanel::ToolsPanel(float x, float y, float width, float height) : UIPanel("Tools", x, y, width, height) {}

void ToolsPanel::setup() {
  UIPanel::setup();

  // Setup group labels
  toolsLabel_.setup("--- TOOLS ---", "");
  layoutsLabel_.setup("--- LAYOUTS ---", "");
  cameraLabel_.setup("--- CAMERA ---", "");
  objects2DLabel_.setup("--- 2D OBJECTS ---", "");
  objects3DLabel_.setup("--- 3D OBJECTS ---", "");

  // Setup tool buttons
  selectToolBtn_.setup("Select (S)");
  moveToolBtn_.setup("Move (W)");
  rotateToolBtn_.setup("Rotate (E)");
  scaleToolBtn_.setup("Scale (R)");
  groupBtn_.setup("Group (G)");
  ungroupBtn_.setup("Ungroup (Shift+G)");

  // Setup layout buttons
  layoutSingleBtn_.setup("Single View");
  layoutQuadBtn_.setup("Quad View");
  layoutVerticalBtn_.setup("Vertical Split");
  layoutHorizontalBtn_.setup("Horizontal Split");

  // Setup camera control buttons
  camPerspBtn_.setup("Perspective");
  camOrthoBtn_.setup("Orthographic");
  camTopBtn_.setup("Top");
  camBottomBtn_.setup("Bottom");
  camFrontBtn_.setup("Front");
  camBackBtn_.setup("Back");
  camLeftBtn_.setup("Left");
  camRightBtn_.setup("Right");

  // Setup object creation buttons
  createRectBtn_.setup("Rectangle");
  createEllipseBtn_.setup("Ellipse");
  createPolygonBtn_.setup("Polygon");
  createStarBtn_.setup("Star");
  createLineBtn_.setup("Line");
  createTriangleBtn_.setup("Triangle");

  createCubeBtn_.setup("Cube");
  createSphereBtn_.setup("Sphere");
  createLightBtn_.setup("Light");
  createCameraBtn_.setup("Camera");

  // Setup lighting toggle (activé par défaut)
  lightingToggle_.setup("Lighting Enabled", true);

  // Position buttons
  float yPos = 20;
  float spacing = 30;

  selectToolBtn_.setPosition(10, yPos);
  yPos += spacing;
  moveToolBtn_.setPosition(10, yPos);
  yPos += spacing;
  rotateToolBtn_.setPosition(10, yPos);
  yPos += spacing;
  scaleToolBtn_.setPosition(10, yPos);

  yPos += 40; // Separator

  createRectBtn_.setPosition(10, yPos);
  yPos += spacing;
  createEllipseBtn_.setPosition(10, yPos);
  yPos += spacing;
  createPolygonBtn_.setPosition(10, yPos);
  yPos += spacing;
  createStarBtn_.setPosition(10, yPos);
  yPos += spacing;
  createLineBtn_.setPosition(10, yPos);
  yPos += spacing;
  createTriangleBtn_.setPosition(10, yPos);

  yPos += 40; // Separator

  createCubeBtn_.setPosition(10, yPos);
  yPos += spacing;
  createSphereBtn_.setPosition(10, yPos);
  yPos += spacing;
  createLightBtn_.setPosition(10, yPos);
  yPos += spacing;
  createCameraBtn_.setPosition(10, yPos);

  // Add buttons to gui panel with group labels

  // TOOLS group
  guiPanel_.add(&toolsLabel_);
  guiPanel_.add(&selectToolBtn_);
  guiPanel_.add(&moveToolBtn_);
  guiPanel_.add(&rotateToolBtn_);
  guiPanel_.add(&scaleToolBtn_);
  guiPanel_.add(&groupBtn_);
  guiPanel_.add(&ungroupBtn_);

  // LAYOUTS group
  guiPanel_.add(&layoutsLabel_);
  guiPanel_.add(&layoutSingleBtn_);
  guiPanel_.add(&layoutQuadBtn_);
  guiPanel_.add(&layoutVerticalBtn_);
  guiPanel_.add(&layoutHorizontalBtn_);

  // CAMERA group
  guiPanel_.add(&cameraLabel_);
  guiPanel_.add(&camPerspBtn_);
  guiPanel_.add(&camOrthoBtn_);
  guiPanel_.add(&camTopBtn_);
  guiPanel_.add(&camBottomBtn_);
  guiPanel_.add(&camFrontBtn_);
  guiPanel_.add(&camBackBtn_);
  guiPanel_.add(&camLeftBtn_);
  guiPanel_.add(&camRightBtn_);

  // 2D OBJECTS group
  guiPanel_.add(&objects2DLabel_);
  guiPanel_.add(&createRectBtn_);
  guiPanel_.add(&createEllipseBtn_);
  guiPanel_.add(&createPolygonBtn_);
  guiPanel_.add(&createStarBtn_);
  guiPanel_.add(&createLineBtn_);
  guiPanel_.add(&createTriangleBtn_);

  // 3D OBJECTS group
  guiPanel_.add(&objects3DLabel_);
  guiPanel_.add(&createCubeBtn_);
  guiPanel_.add(&createSphereBtn_);
  guiPanel_.add(&createLightBtn_);
  guiPanel_.add(&createCameraBtn_);

  // LIGHTING group
  guiPanel_.add(&lightingToggle_);

  // Connect events
  selectToolBtn_.addListener(this, &ToolsPanel::onSelectTool);
  moveToolBtn_.addListener(this, &ToolsPanel::onMoveTool);
  rotateToolBtn_.addListener(this, &ToolsPanel::onRotateTool);
  scaleToolBtn_.addListener(this, &ToolsPanel::onScaleTool);
  groupBtn_.addListener(this, &ToolsPanel::onGroupObjects);
  ungroupBtn_.addListener(this, &ToolsPanel::onUngroupObjects);

  layoutSingleBtn_.addListener(this, &ToolsPanel::onLayoutSingle);
  layoutQuadBtn_.addListener(this, &ToolsPanel::onLayoutQuad);
  layoutVerticalBtn_.addListener(this, &ToolsPanel::onLayoutVertical);
  layoutHorizontalBtn_.addListener(this, &ToolsPanel::onLayoutHorizontal);

  camPerspBtn_.addListener(this, &ToolsPanel::onCamPersp);
  camOrthoBtn_.addListener(this, &ToolsPanel::onCamOrtho);
  camTopBtn_.addListener(this, &ToolsPanel::onCamTop);
  camBottomBtn_.addListener(this, &ToolsPanel::onCamBottom);
  camFrontBtn_.addListener(this, &ToolsPanel::onCamFront);
  camBackBtn_.addListener(this, &ToolsPanel::onCamBack);
  camLeftBtn_.addListener(this, &ToolsPanel::onCamLeft);
  camRightBtn_.addListener(this, &ToolsPanel::onCamRight);

  lightingToggle_.addListener(this, &ToolsPanel::onLightingToggle);

  createRectBtn_.addListener(this, &ToolsPanel::onCreateRect);
  createEllipseBtn_.addListener(this, &ToolsPanel::onCreateEllipse);
  createPolygonBtn_.addListener(this, &ToolsPanel::onCreatePolygon);
  createStarBtn_.addListener(this, &ToolsPanel::onCreateStar);
  createLineBtn_.addListener(this, &ToolsPanel::onCreateLine);
  createTriangleBtn_.addListener(this, &ToolsPanel::onCreateTriangle);

  createCubeBtn_.addListener(this, &ToolsPanel::onCreateCube);
  createSphereBtn_.addListener(this, &ToolsPanel::onCreateSphere);
  createLightBtn_.addListener(this, &ToolsPanel::onCreateLight);
  createCameraBtn_.addListener(this, &ToolsPanel::onCreateCamera);
}

void ToolsPanel::update() {
  UIPanel::update();

  // Update button states based on active tool
  // This will be called from outside with the current tool
}

void ToolsPanel::draw() {
  if (!visible_)
    return;

  UIPanel::draw();
}

void ToolsPanel::setToolCallback(std::function<void(const std::string&)> callback) {
  toolCallback_ = callback;
}

void ToolsPanel::setCreateObjectCallback(std::function<void(const std::string&)> callback) {
  createObjectCallback_ = callback;
}

void ToolsPanel::setLayoutCallback(std::function<void(int)> callback) {
  layoutCallback_ = callback;
}

void ToolsPanel::setCameraControlCallback(std::function<void(const std::string&, int)> callback) {
  cameraControlCallback_ = callback;
}

void ToolsPanel::onSelectTool() {
  if (toolCallback_)
    toolCallback_("Select");
}

void ToolsPanel::onMoveTool() {
  if (toolCallback_)
    toolCallback_("Translate");
}

void ToolsPanel::onRotateTool() {
  if (toolCallback_)
    toolCallback_("Rotate");
}

void ToolsPanel::onScaleTool() {
  if (toolCallback_)
    toolCallback_("Scale");
}

void ToolsPanel::onCreateRect() {
  if (createObjectCallback_)
    createObjectCallback_("Rectangle2D");
}

void ToolsPanel::onCreateEllipse() {
  if (createObjectCallback_)
    createObjectCallback_("Ellipse2D");
}

void ToolsPanel::onCreatePolygon() {
  if (createObjectCallback_)
    createObjectCallback_("Polygon2D");
}

void ToolsPanel::onCreateStar() {
  if (createObjectCallback_)
    createObjectCallback_("Star2D");
}

void ToolsPanel::onCreateLine() {
  if (createObjectCallback_)
    createObjectCallback_("Line2D");
}

void ToolsPanel::onCreateTriangle() {
  if (createObjectCallback_)
    createObjectCallback_("Triangle2D");
}

void ToolsPanel::onCreateCube() {
  if (createObjectCallback_)
    createObjectCallback_("Cube3D");
}

void ToolsPanel::onCreateSphere() {
  if (createObjectCallback_)
    createObjectCallback_("Sphere3D");
}

void ToolsPanel::onCreateLight() {
  if (createObjectCallback_)
    createObjectCallback_("Light");
}

void ToolsPanel::onCreateCamera() {
  if (createObjectCallback_)
    createObjectCallback_("Camera");
}

void ToolsPanel::onGroupObjects() {
  // TODO: Appeler GroupTool::createGroupFromSelection() via une callback
  // Pour l'instant, on envoie un événement via toolCallback_ pour que Application le gère
  if (toolCallback_)
    toolCallback_("Group");
}

void ToolsPanel::onUngroupObjects() {
  if (toolCallback_)
    toolCallback_("Ungroup");
}

void ToolsPanel::onLayoutSingle() {
  if (layoutCallback_)
    layoutCallback_(0); // 0 = Single
}

void ToolsPanel::onLayoutQuad() {
  if (layoutCallback_)
    layoutCallback_(1); // 1 = Quad
}

void ToolsPanel::onLayoutVertical() {
  if (layoutCallback_)
    layoutCallback_(2); // 2 = Vertical Split
}

void ToolsPanel::onLayoutHorizontal() {
  if (layoutCallback_)
    layoutCallback_(3); // 3 = Horizontal Split
}

void ToolsPanel::onCamPersp() {
  if (cameraControlCallback_)
    cameraControlCallback_("projection", 0); // 0 = Perspective
}

void ToolsPanel::onCamOrtho() {
  if (cameraControlCallback_)
    cameraControlCallback_("projection", 1); // 1 = Orthographic
}

void ToolsPanel::onCamTop() {
  if (cameraControlCallback_)
    cameraControlCallback_("view", 0); // 0 = Top
}

void ToolsPanel::onCamBottom() {
  if (cameraControlCallback_)
    cameraControlCallback_("view", 1); // 1 = Bottom
}

void ToolsPanel::onCamFront() {
  if (cameraControlCallback_)
    cameraControlCallback_("view", 2); // 2 = Front
}

void ToolsPanel::onCamBack() {
  if (cameraControlCallback_)
    cameraControlCallback_("view", 3); // 3 = Back
}

void ToolsPanel::onCamLeft() {
  if (cameraControlCallback_)
    cameraControlCallback_("view", 4); // 4 = Left
}

void ToolsPanel::onCamRight() {
  if (cameraControlCallback_)
    cameraControlCallback_("view", 5); // 5 = Right
}

void ToolsPanel::updateToolButtons(const std::string& activeTool) {
  // Update button visual states
  selectToolBtn_.setBackgroundColor(activeTool == "Select" ? ofColor::green : ofColor::darkGreen);
  moveToolBtn_.setBackgroundColor(activeTool == "Translate" ? ofColor::green : ofColor::darkGreen);
  rotateToolBtn_.setBackgroundColor(activeTool == "Rotate" ? ofColor::green : ofColor::darkGreen);
  scaleToolBtn_.setBackgroundColor(activeTool == "Scale" ? ofColor::green : ofColor::darkGreen);
}

void ToolsPanel::setLightingCallback(std::function<void(bool)> callback) {
  lightingCallback_ = callback;
}

void ToolsPanel::onLightingToggle(bool& value) {
  if (lightingCallback_) {
    lightingCallback_(value);
  }
}

} // namespace ui
