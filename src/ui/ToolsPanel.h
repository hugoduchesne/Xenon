#pragma once

#include "UIManager.h"
#include "ofxGui.h"

namespace ui {

/**
 * @brief Panneau des outils
 *
 * Affiche les boutons pour les outils (Select, Move, Rotate, Scale)
 * et les boutons de création d'objets
 */
class ToolsPanel : public UIPanel {
public:
  ToolsPanel(float x, float y, float width, float height);

  void setup() override;
  void update() override;
  void draw() override;

  // Callbacks pour les outils
  void setToolCallback(std::function<void(const std::string&)> callback);

  // Callbacks pour la création d'objets
  void setCreateObjectCallback(std::function<void(const std::string&)> callback);

  // Callback pour changement de layout
  void setLayoutCallback(std::function<void(int)> callback);

  // Callback pour contrôles caméra
  void setCameraControlCallback(std::function<void(const std::string&, int)> callback);

  // NOTE: Lighting callback supprimé - maintenant géré par RenderPanel
  // void setLightingCallback(std::function<void(bool)> callback);

private:
  // Labels de groupe
  ofxLabel toolsLabel_;
  ofxLabel layoutsLabel_;
  ofxLabel cameraLabel_;
  ofxLabel objects2DLabel_;
  ofxLabel objects3DLabel_;

  // Outils
  ofxButton selectToolBtn_;
  ofxButton moveToolBtn_;
  ofxButton rotateToolBtn_;
  ofxButton scaleToolBtn_;
  ofxButton groupBtn_;   // Bouton pour grouper les objets sélectionnés
  ofxButton ungroupBtn_; // Bouton pour dégrouper un groupe

  // Layouts
  ofxButton layoutSingleBtn_;
  ofxButton layoutQuadBtn_;
  ofxButton layoutVerticalBtn_;
  ofxButton layoutHorizontalBtn_;

  // Contrôles caméra
  ofxButton camPerspBtn_;
  ofxButton camOrthoBtn_;
  ofxButton camTopBtn_;
  ofxButton camBottomBtn_;
  ofxButton camFrontBtn_;
  ofxButton camBackBtn_;
  ofxButton camLeftBtn_;
  ofxButton camRightBtn_;

  // Création d'objets 2D
  ofxButton createRectBtn_;
  ofxButton createEllipseBtn_;
  ofxButton createPolygonBtn_;
  ofxButton createStarBtn_;
  ofxButton createLineBtn_;
  ofxButton createTriangleBtn_;

  // Création d'objets 3D
  ofxButton createCubeBtn_;
  ofxButton createSphereBtn_;

  // NOTE: Toggle éclairage supprimé - maintenant géré par RenderPanel
  // ofxToggle lightingToggle_;

  // Callbacks
  std::function<void(const std::string&)> toolCallback_;
  std::function<void(const std::string&)> createObjectCallback_;
  std::function<void(int)> layoutCallback_;
  std::function<void(const std::string&, int)> cameraControlCallback_;
  // NOTE: Lighting callback supprimé
  // std::function<void(bool)> lightingCallback_;

  // Event handlers
  void onSelectTool();
  void onMoveTool();
  void onRotateTool();
  void onScaleTool();
  void onGroupObjects();
  void onUngroupObjects();

  void onCreateRect();
  void onCreateEllipse();
  void onCreatePolygon();
  void onCreateStar();
  void onCreateLine();
  void onCreateTriangle();

  void onCreateCube();
  void onCreateSphere();

  void onLayoutSingle();
  void onLayoutQuad();
  void onLayoutVertical();
  void onLayoutHorizontal();

  void onCamPersp();
  void onCamOrtho();
  void onCamTop();
  void onCamBottom();
  void onCamFront();
  void onCamBack();
  void onCamLeft();
  void onCamRight();

  // NOTE: Lighting handler supprimé
  // void onLightingToggle(bool& value);

  void updateToolButtons(const std::string& activeTool);
};

} // namespace ui
