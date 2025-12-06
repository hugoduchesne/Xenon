#include "PropertiesPanel.h"

#include "editor/History.h"
#include "editor/commands/TransformCommand.h"
#include "primitives/2d/Ellipse2D.h"
#include "primitives/2d/Line2D.h"
#include "primitives/2d/Polygon2D.h"
#include "primitives/2d/Rectangle2D.h"
#include "primitives/2d/Star2D.h"
#include "primitives/3d/Cube3D.h"
#include "primitives/3d/Sphere3D.h"
#include "render/VariantManager.h"
#include "scene/Object2D.h"
#include "scene/Object3D.h"
#include "tools/RotateTool.h"
#include "tools/ScaleTool.h"
#include "tools/ToolManager.h"
#include "tools/TranslateTool.h"

namespace ui {

PropertiesPanel::PropertiesPanel(float x, float y, float width, float height)
    : UIPanel("Properties", x, y, width, height)
    , selectionManager_(nullptr)
    , toolManager_(nullptr)
    , currentObject_(nullptr)
    , hasObject2D_(false)
    , hasObject3D_(false)
    , hasRectangle2D_(false)
    , hasEllipse2D_(false)
    , hasPolygon2D_(false)
    , hasStar2D_(false)
    , hasLine2D_(false)
    , isUpdatingFromObject_(false)
    , wasTransforming_(false)
    , showBounds_(false) {}

void PropertiesPanel::setup() {
  UIPanel::setup();

  // Paramètres de scène
  bgColorSlider_.setup("Background", ofColor(50), ofColor::black, ofColor::white);

  // Position
  posXSlider_.setup("Position X", 0, -1000, 1000);
  posYSlider_.setup("Position Y", 0, -1000, 1000);
  posZSlider_.setup("Position Z", 0, -1000, 1000);

  // Rotation et échelle
  rotationSlider_.setup("Rotation", 0, -360, 360);
  scaleXSlider_.setup("Scale X", 1, 0.01, 100);
  scaleYSlider_.setup("Scale Y", 1, 0.01, 100);

  // Couleurs
  fillColorSlider_.setup("Fill Color", ofColor::white, ofColor::black, ofColor::white);
  strokeColorSlider_.setup("Stroke Color", ofColor::black, ofColor::black, ofColor::white);
  strokeWidthSlider_.setup("Stroke Width", 1, 0, 10);

  // Taille (pour toutes les formes 2D)
  widthSlider_.setup("Width", 100, 10, 500);
  heightSlider_.setup("Height", 60, 10, 500);

  // Propriétés 3D
  rotationXSlider_.setup("Rotation X", 0, -360, 360);
  rotationYSlider_.setup("Rotation Y", 0, -360, 360);
  rotationZSlider_.setup("Rotation Z", 0, -360, 360);
  scaleZSlider_.setup("Scale Z", 1, 0.01, 100);

  // Matériaux 3D
  colorSlider3D_.setup("Color", ofColor::white, ofColor::black, ofColor::white);
  specularColorSlider_.setup("Specular", ofColor::white, ofColor::black, ofColor::white);
  shininessSlider_.setup("Shininess", 32, 0, 128);
  reflectivitySlider_.setup("Reflectivity", 0.0f, 0.0f, 1.0f);  // ✅ NEW
  wireframeToggle_.setup("Wireframe", false);
  showBoundsToggle_.setup("Show Bounds", false);

  // Ajouter au panel (2D par défaut, les 3D seront ajoutés dynamiquement)
  guiPanel_.add(&bgColorSlider_);
  guiPanel_.add(&posXSlider_);
  guiPanel_.add(&posYSlider_);
  guiPanel_.add(&posZSlider_);
  guiPanel_.add(&rotationSlider_);
  guiPanel_.add(&scaleXSlider_);
  guiPanel_.add(&scaleYSlider_);
  guiPanel_.add(&fillColorSlider_);
  guiPanel_.add(&strokeColorSlider_);
  guiPanel_.add(&strokeWidthSlider_);
  guiPanel_.add(&widthSlider_);
  guiPanel_.add(&heightSlider_);

  // Connecter les callbacks - ofxGui utilise des ofParameter avec des callbacks spécifiques
  posXSlider_.addListener(this, &PropertiesPanel::onPositionChanged);
  posYSlider_.addListener(this, &PropertiesPanel::onPositionChanged);
  posZSlider_.addListener(this, &PropertiesPanel::onPositionZChanged);
  rotationSlider_.addListener(this, &PropertiesPanel::onRotationChanged);
  scaleXSlider_.addListener(this, &PropertiesPanel::onScaleChanged);
  scaleYSlider_.addListener(this, &PropertiesPanel::onScaleChanged);
  // Note: ofxColorSlider n'a pas de addListener, on met à jour dans update() à la place
  strokeWidthSlider_.addListener(this, &PropertiesPanel::onStrokeWidthChanged);
  widthSlider_.addListener(this, &PropertiesPanel::onSizeChanged);
  heightSlider_.addListener(this, &PropertiesPanel::onSizeChanged);

  // Callbacks 3D (les sliders X/Y/Z partagés doivent aussi appeler les callbacks 3D)
  posZSlider_.addListener(this, &PropertiesPanel::onPosition3DChanged);
  // On ajoute aussi les callbacks 3D pour X et Y (en plus des 2D)
  // Les callbacks 2D vont vérifier hasObject3D_ pour ne pas s'exécuter
  rotationXSlider_.addListener(this, &PropertiesPanel::onRotation3DChanged);
  rotationYSlider_.addListener(this, &PropertiesPanel::onRotation3DChanged);
  rotationZSlider_.addListener(this, &PropertiesPanel::onRotation3DChanged);
  scaleZSlider_.addListener(this, &PropertiesPanel::onScale3DChanged);
  shininessSlider_.addListener(this, &PropertiesPanel::onMaterialChanged);
  reflectivitySlider_.addListener(this, &PropertiesPanel::onMaterialChanged);  // ✅ NEW
  wireframeToggle_.addListener(this, &PropertiesPanel::onWireframeChanged);
  showBoundsToggle_.addListener(this, &PropertiesPanel::onShowBoundsChanged);
}

void PropertiesPanel::update() {
  UIPanel::update();

  handleBackgroundColorChange();
  handleSelectionChange();
  handleToolTransformationEnd();
  handleColorSliderChanges();
  handleTransform3DSliderChanges();
  handlePendingSliderCommand(); // Enregistrer commande si slider drag terminé

  // VARIANTS : Désactivé
  /*
  for (size_t i = 0; i < variantButtons_.size(); ++i) {
    if (variantButtons_[i]) {
      bool isClicked = static_cast<bool>(*variantButtons_[i]);
      if (isClicked) {
        onVariantButtonPressed(variantIndices_[i]);
        break;
      }
    }
  }
  */
}

void PropertiesPanel::draw() {
  if (!visible_)
    return;

  UIPanel::draw();
}

void PropertiesPanel::setSelectionManager(scene::SelectionManager* selectionManager) {
  selectionManager_ = selectionManager;
}

void PropertiesPanel::setToolManager(tools::ToolManager* toolManager) {
  toolManager_ = toolManager;
}

void PropertiesPanel::setHistory(editor::History* history) {
  history_ = history;
}

void PropertiesPanel::setSceneManager(scene::SceneManager* sceneManager) {
  sceneManager_ = sceneManager;
}

void PropertiesPanel::setVariantManager(rendering::VariantManager* variantManager) {
  variantManager_ = variantManager;
}

void PropertiesPanel::updateProperties() {
  if (!selectionManager_)
    return;

  // Activer le flag pour éviter les callbacks pendant la mise à jour
  isUpdatingFromObject_ = true;

  auto selectedObjects = selectionManager_->getSelectedObjects();
  if (selectedObjects.empty()) {
    currentObject_ = nullptr;
    hasObject2D_ = false;
    hasRectangle2D_ = false;
    hasEllipse2D_ = false;
    isUpdatingFromObject_ = false;
    return;
  }

  // Pour l'instant, on ne gère qu'un seul objet sélectionné
  currentObject_ = selectedObjects[0];

  // Détecter le type d'objet (Object2D hérite d'Object3D, donc tester 2D en premier !)
  hasObject2D_ = dynamic_cast<scene::Object2D*>(currentObject_) != nullptr;
  hasObject3D_ = !hasObject2D_ && dynamic_cast<scene::Object3D*>(currentObject_) != nullptr;
  hasRectangle2D_ = dynamic_cast<scene::Rectangle2D*>(currentObject_) != nullptr;
  hasEllipse2D_ = dynamic_cast<scene::Ellipse2D*>(currentObject_) != nullptr;
  hasLine2D_ = dynamic_cast<scene::Line2D*>(currentObject_) != nullptr;

  if (hasObject2D_) {
    // Objet 2D
    auto* obj2D = static_cast<scene::Object2D*>(currentObject_);
    auto pos = obj2D->getPosition();
    auto rotation = obj2D->getRotation();
    auto scale = obj2D->getScale();

    posXSlider_ = pos.x;
    posYSlider_ = pos.y;
    posZSlider_ = obj2D->getPosition3D().z;
    rotationSlider_ = rotation;
    scaleXSlider_ = scale.x;
    scaleYSlider_ = scale.y;

    // Couleurs
    auto fillColor = obj2D->getFillColor();
    auto strokeColor = obj2D->getStrokeColor();
    auto strokeWidth = obj2D->getStrokeWidth();

    fillColorSlider_ = fillColor;
    strokeColorSlider_ = strokeColor;
    strokeWidthSlider_ = strokeWidth;
  } else if (hasObject3D_) {
    // Objet 3D pur (pas un Object2D)
    auto* obj3D = static_cast<scene::Object3D*>(currentObject_);
    auto pos3D = obj3D->getPosition3D();
    auto rot3D = obj3D->getRotation3D();
    auto scale3D = obj3D->getScale3D();

    posXSlider_ = pos3D.x;
    posYSlider_ = pos3D.y;
    posZSlider_ = pos3D.z;
    // Convertir radians → degrés pour l'affichage
    rotationXSlider_ = glm::degrees(rot3D.x);
    rotationYSlider_ = glm::degrees(rot3D.y);
    rotationZSlider_ = glm::degrees(rot3D.z);
    scaleXSlider_ = scale3D.x;
    scaleYSlider_ = scale3D.y;
    scaleZSlider_ = scale3D.z;

    // Matériaux
    colorSlider3D_ = obj3D->getColor();
    specularColorSlider_ = obj3D->getSpecularColor();
    shininessSlider_ = obj3D->getShininess();
    reflectivitySlider_ = obj3D->getReflectivity();  // ✅ NEW
    wireframeToggle_.setup("Wireframe", false);
  }

  if (hasRectangle2D_) {
    auto* rect = static_cast<scene::Rectangle2D*>(currentObject_);
    widthSlider_ = rect->getWidth();
    heightSlider_ = rect->getHeight();
  }

  if (hasEllipse2D_) {
    auto* ellipse = static_cast<scene::Ellipse2D*>(currentObject_);
    widthSlider_ = ellipse->getWidth();
    heightSlider_ = ellipse->getHeight();
  }

  if (hasLine2D_) {
    auto* line = static_cast<scene::Line2D*>(currentObject_);
    widthSlider_ = line->getLength();
    heightSlider_ = 0.0f; // Lock height pour les lignes
  }

  // Reconstruire le panel pour afficher les bons contrôles
  rebuildPanel();

  // Désactiver le flag
  isUpdatingFromObject_ = false;
}

void PropertiesPanel::rebuildPanel() {
  // Vider le panel
  guiPanel_.clear();

  // Ajouter le background (toujours visible)
  guiPanel_.add(&bgColorSlider_);

  if (hasObject3D_) {
    // Contrôles pour objets 3D
    guiPanel_.add(&posXSlider_);
    guiPanel_.add(&posYSlider_);
    guiPanel_.add(&posZSlider_);
    guiPanel_.add(&rotationXSlider_);
    guiPanel_.add(&rotationYSlider_);
    guiPanel_.add(&rotationZSlider_);
    guiPanel_.add(&scaleXSlider_);
    guiPanel_.add(&scaleYSlider_);
    guiPanel_.add(&scaleZSlider_);
    guiPanel_.add(&colorSlider3D_);
    guiPanel_.add(&specularColorSlider_);
    guiPanel_.add(&shininessSlider_);
    guiPanel_.add(&reflectivitySlider_);  // ✅ NEW
    guiPanel_.add(&wireframeToggle_);
    guiPanel_.add(&showBoundsToggle_);

    // VARIANTS : Désactivé (UI trop encombrée)
    /*
    if (variantManager_ && currentObject_) {
      std::string meshType = currentObject_->getTypeIcon();
      const auto& variants = variantManager_->getVariants(meshType);

      if (!variants.empty()) {
        variantLabel_.setup("Variants", "");
        guiPanel_.add(&variantLabel_);

        variantButtons_.clear();
        variantIndices_.clear();
        for (size_t i = 0; i < variants.size(); ++i) {
          auto button = std::make_shared<ofxButton>();
          button->setup(variants[i].name);
          variantIndices_.push_back(static_cast<int>(i));
          variantButtons_.push_back(button);
          guiPanel_.add(button.get());
        }
      }
    }
    */
  } else if (hasObject2D_) {
    // Contrôles pour objets 2D
    guiPanel_.add(&posXSlider_);
    guiPanel_.add(&posYSlider_);
    guiPanel_.add(&posZSlider_);
    guiPanel_.add(&rotationSlider_);
    guiPanel_.add(&scaleXSlider_);
    guiPanel_.add(&scaleYSlider_);
    guiPanel_.add(&fillColorSlider_);
    guiPanel_.add(&strokeColorSlider_);
    guiPanel_.add(&strokeWidthSlider_);
    guiPanel_.add(&widthSlider_);
    guiPanel_.add(&heightSlider_);

    // VARIANTS : Désactivé (UI trop encombrée)
    /*
    if (variantManager_ && currentObject_) {
      std::string meshType = currentObject_->getTypeIcon();
      const auto& variants = variantManager_->getVariants(meshType);

      if (!variants.empty()) {
        variantLabel_.setup("Variants", "");
        guiPanel_.add(&variantLabel_);

        variantButtons_.clear();
        variantIndices_.clear();
        for (size_t i = 0; i < variants.size(); ++i) {
          auto button = std::make_shared<ofxButton>();
          button->setup(variants[i].name);
          variantIndices_.push_back(static_cast<int>(i));
          variantButtons_.push_back(button);
          guiPanel_.add(button.get());
        }
      }
    }
    */
  }
}

// === Fonctions extraites de update() (Lot #1 refactor) ===

void PropertiesPanel::handleBackgroundColorChange() {
  static ofColor lastBgColor = ofColor(50);
  ofColor currentBgColor = static_cast<ofColor>(bgColorSlider_);
  if (currentBgColor != lastBgColor) {
    lastBgColor = currentBgColor;
    if (bgColorCallback_) {
      bgColorCallback_(currentBgColor);
    }
  }
}

void PropertiesPanel::handleSelectionChange() {
  if (!selectionManager_)
    return;

  auto selectedObjects = selectionManager_->getSelectedObjects();
  scene::SceneObject* newSelection = selectedObjects.empty() ? nullptr : selectedObjects[0];

  if (newSelection != currentObject_) {
    updateProperties();
  }
}

void PropertiesPanel::handleToolTransformationEnd() {
  if (!currentObject_ || !toolManager_)
    return;

  // Vérifier si un outil de transformation est actif
  bool isTransforming = false;
  if (auto* translateTool = dynamic_cast<tools::TranslateTool*>(toolManager_->getActiveTool())) {
    isTransforming = translateTool->isTranslating();
  } else if (auto* rotateTool = dynamic_cast<tools::RotateTool*>(toolManager_->getActiveTool())) {
    isTransforming = rotateTool->isRotating();
  } else if (auto* scaleTool = dynamic_cast<tools::ScaleTool*>(toolManager_->getActiveTool())) {
    isTransforming = scaleTool->isScaling();
  }

  // Détecter la transition : était en train de transformer → n'est plus en train de transformer
  if (wasTransforming_ && !isTransforming) {
    // Un outil vient de se terminer ! Synchroniser les sliders avec l'objet
    if (hasObject3D_) {
      auto* obj3D = static_cast<scene::Object3D*>(currentObject_);
      glm::vec3 currentPos = obj3D->getPosition3D();
      glm::vec3 currentRot = obj3D->getRotation3D();
      glm::vec3 currentScale = obj3D->getScale3D();

      isUpdatingFromObject_ = true;
      posXSlider_ = currentPos.x;
      posYSlider_ = currentPos.y;
      posZSlider_ = currentPos.z;
      // Convertir radians → degrés pour l'affichage
      rotationXSlider_ = glm::degrees(currentRot.x);
      rotationYSlider_ = glm::degrees(currentRot.y);
      rotationZSlider_ = glm::degrees(currentRot.z);
      scaleXSlider_ = currentScale.x;
      scaleYSlider_ = currentScale.y;
      scaleZSlider_ = currentScale.z;
      isUpdatingFromObject_ = false;
    } else if (hasObject2D_) {
      auto* obj2D = static_cast<scene::Object2D*>(currentObject_);
      glm::vec2 currentPos = obj2D->getPosition();
      float currentRot = obj2D->getRotation();
      glm::vec2 currentScale = obj2D->getScale();

      isUpdatingFromObject_ = true;
      posXSlider_ = currentPos.x;
      posYSlider_ = currentPos.y;
      rotationSlider_ = currentRot;
      scaleXSlider_ = currentScale.x;
      scaleYSlider_ = currentScale.y;
      isUpdatingFromObject_ = false;
    }
  }

  wasTransforming_ = isTransforming;
}

void PropertiesPanel::handleColorSliderChanges() {
  if (!currentObject_ || !hasObject2D_)
    return;

  auto* obj2D = static_cast<scene::Object2D*>(currentObject_);

  // Vérifier si les couleurs ont changé depuis les sliders
  ofColor sliderFillColor = static_cast<ofColor>(fillColorSlider_);
  ofColor sliderStrokeColor = static_cast<ofColor>(strokeColorSlider_);
  ofColor objectFillColor = obj2D->getFillColor();
  ofColor objectStrokeColor = obj2D->getStrokeColor();

  // Comparer chaque composante pour éviter les problèmes de précision
  if (sliderFillColor.r != objectFillColor.r || sliderFillColor.g != objectFillColor.g
      || sliderFillColor.b != objectFillColor.b || sliderFillColor.a != objectFillColor.a) {
    obj2D->setFillColor(sliderFillColor);
  }

  if (sliderStrokeColor.r != objectStrokeColor.r || sliderStrokeColor.g != objectStrokeColor.g
      || sliderStrokeColor.b != objectStrokeColor.b || sliderStrokeColor.a != objectStrokeColor.a) {
    obj2D->setStrokeColor(sliderStrokeColor);
  }
}

void PropertiesPanel::handleTransform3DSliderChanges() {
  if (!currentObject_ || !hasObject3D_ || isUpdatingFromObject_)
    return;

  if (toolManager_) {
    // Vérifier si un outil de transformation est actif
    bool isTransforming = false;
    if (auto* translateTool = dynamic_cast<tools::TranslateTool*>(toolManager_->getActiveTool())) {
      isTransforming = translateTool->isTranslating();
    } else if (auto* rotateTool = dynamic_cast<tools::RotateTool*>(toolManager_->getActiveTool())) {
      isTransforming = rotateTool->isRotating();
    } else if (auto* scaleTool = dynamic_cast<tools::ScaleTool*>(toolManager_->getActiveTool())) {
      isTransforming = scaleTool->isScaling();
    }

    if (isTransforming)
      return; // Ne pas appliquer si un outil est actif
  }

  auto* obj3D = static_cast<scene::Object3D*>(currentObject_);

  // Position 3D
  glm::vec3 currentPos = obj3D->getPosition3D();
  glm::vec3 sliderPos(
      static_cast<float>(posXSlider_), static_cast<float>(posYSlider_), static_cast<float>(posZSlider_));
  if (glm::length(currentPos - sliderPos) > 0.01f) {
    obj3D->setPosition3D(sliderPos);
  }

  // Rotation 3D
  glm::vec3 currentRot = obj3D->getRotation3D();
  // Convertir degrés → radians avant de set
  glm::vec3 sliderRotDegrees(static_cast<float>(rotationXSlider_),
                             static_cast<float>(rotationYSlider_),
                             static_cast<float>(rotationZSlider_));
  glm::vec3 sliderRotRadians = glm::radians(sliderRotDegrees);
  if (glm::length(currentRot - sliderRotRadians) > 0.01f) {
    obj3D->setRotation3D(sliderRotRadians);
  }

  // Scale 3D
  glm::vec3 currentScale = obj3D->getScale3D();
  glm::vec3 sliderScale(static_cast<float>(scaleXSlider_),
                        static_cast<float>(scaleYSlider_),
                        static_cast<float>(scaleZSlider_));
  if (glm::length(currentScale - sliderScale) > 0.01f) {
    obj3D->setScale3D(sliderScale);
  }

  // Couleurs 3D
  ofColor sliderColor = static_cast<ofColor>(colorSlider3D_);
  ofColor sliderSpecular = static_cast<ofColor>(specularColorSlider_);
  ofColor objectColor = obj3D->getColor();
  ofColor objectSpecular = obj3D->getSpecularColor();

  if (sliderColor.r != objectColor.r || sliderColor.g != objectColor.g || sliderColor.b != objectColor.b
      || sliderColor.a != objectColor.a) {
    obj3D->setColor(sliderColor);
  }

  if (sliderSpecular.r != objectSpecular.r || sliderSpecular.g != objectSpecular.g
      || sliderSpecular.b != objectSpecular.b || sliderSpecular.a != objectSpecular.a) {
    obj3D->setSpecularColor(sliderSpecular);
  }
}

// === Callbacks de sliders ===

void PropertiesPanel::onPositionChanged(float& value) {
  if (isUpdatingFromObject_ || !currentObject_)
    return;

  // Gérer à la fois 2D et 3D
  if (hasObject3D_) {
    // Objet 3D : mettre à jour position X/Y
    auto* obj3D = static_cast<scene::Object3D*>(currentObject_);

    // Détecter le début d'un drag slider : sauvegarder l'état initial
    if (!isSliderDragging_ && pendingSliderTransform_ == SliderTransformType::None) {
      sliderInitialPosition_ = obj3D->getPosition3D();
      isSliderDragging_ = true;
      pendingSliderTransform_ = SliderTransformType::Move;
    }

    obj3D->setPosition3D(glm::vec3(
        static_cast<float>(posXSlider_), static_cast<float>(posYSlider_), static_cast<float>(posZSlider_)));
  } else if (hasObject2D_) {
    // Objet 2D : mettre à jour position X/Y
    auto* obj2D = static_cast<scene::Object2D*>(currentObject_);

    // Détecter le début d'un drag slider : sauvegarder l'état initial
    if (!isSliderDragging_ && pendingSliderTransform_ == SliderTransformType::None) {
      sliderInitialPosition_ = obj2D->getLocalPosition();
      isSliderDragging_ = true;
      pendingSliderTransform_ = SliderTransformType::Move;
    }

    obj2D->setPosition(glm::vec2(static_cast<float>(posXSlider_), static_cast<float>(posYSlider_)));
  }
}

void PropertiesPanel::onPositionZChanged(float& value) {
  if (isUpdatingFromObject_ || !currentObject_)
    return;

  // Ne gérer que les objets 2D ici (les 3D sont gérés par onPosition3DChanged)
  if (hasObject2D_ && !hasObject3D_) {
    auto* obj2D = static_cast<scene::Object2D*>(currentObject_);

    // Détecter le début d'un drag slider : sauvegarder l'état initial
    if (!isSliderDragging_ && pendingSliderTransform_ == SliderTransformType::None) {
      sliderInitialPosition_ = obj2D->getLocalPosition();
      isSliderDragging_ = true;
      pendingSliderTransform_ = SliderTransformType::Move;
    }

    glm::vec3 pos3D = obj2D->getPosition3D();
    pos3D.z = static_cast<float>(posZSlider_);
    obj2D->setPosition3D(pos3D);
  }
}

void PropertiesPanel::onRotationChanged(float& value) {
  if (isUpdatingFromObject_ || !currentObject_)
    return;

  // Ne gérer que les objets 2D ici (les 3D sont gérés par onRotation3DChanged)
  if (hasObject2D_ && !hasObject3D_) {
    auto* obj2D = static_cast<scene::Object2D*>(currentObject_);

    // Détecter le début d'un drag slider : sauvegarder l'état initial
    if (!isSliderDragging_ && pendingSliderTransform_ == SliderTransformType::None) {
      sliderInitialRotation_ = obj2D->getLocalRotation();
      isSliderDragging_ = true;
      pendingSliderTransform_ = SliderTransformType::Rotate;
    }

    obj2D->setRotation(static_cast<float>(rotationSlider_));
  }
}

void PropertiesPanel::onScaleChanged(float& value) {
  if (isUpdatingFromObject_ || !currentObject_)
    return;

  // Gérer à la fois 2D et 3D
  if (hasObject3D_) {
    // Objet 3D : mettre à jour scale X/Y
    auto* obj3D = static_cast<scene::Object3D*>(currentObject_);

    // Détecter le début d'un drag slider : sauvegarder l'état initial
    if (!isSliderDragging_ && pendingSliderTransform_ == SliderTransformType::None) {
      sliderInitialScale_ = obj3D->getScale3D();
      isSliderDragging_ = true;
      pendingSliderTransform_ = SliderTransformType::Scale;
    }

    obj3D->setScale3D(glm::vec3(static_cast<float>(scaleXSlider_),
                                static_cast<float>(scaleYSlider_),
                                static_cast<float>(scaleZSlider_)));
  } else if (hasObject2D_) {
    // Objet 2D : mettre à jour scale X/Y
    auto* obj2D = static_cast<scene::Object2D*>(currentObject_);

    // Détecter le début d'un drag slider : sauvegarder l'état initial
    if (!isSliderDragging_ && pendingSliderTransform_ == SliderTransformType::None) {
      sliderInitialScale_ = obj2D->getLocalScale();
      isSliderDragging_ = true;
      pendingSliderTransform_ = SliderTransformType::Scale;
    }

    obj2D->setScale(glm::vec2(static_cast<float>(scaleXSlider_), static_cast<float>(scaleYSlider_)));
  }
}

void PropertiesPanel::onStrokeWidthChanged(float& value) {
  if (isUpdatingFromObject_ || !currentObject_ || !hasObject2D_)
    return;

  auto* obj2D = static_cast<scene::Object2D*>(currentObject_);
  obj2D->setStrokeWidth(static_cast<float>(strokeWidthSlider_));
}

void PropertiesPanel::onSizeChanged(float& value) {
  if (isUpdatingFromObject_)
    return;

  if (hasRectangle2D_) {
    auto* rect = static_cast<scene::Rectangle2D*>(currentObject_);
    rect->setSize(static_cast<float>(widthSlider_), static_cast<float>(heightSlider_));
  }

  if (hasEllipse2D_) {
    auto* ellipse = static_cast<scene::Ellipse2D*>(currentObject_);
    ellipse->setSize(static_cast<float>(widthSlider_), static_cast<float>(heightSlider_));
  }

  if (hasLine2D_) {
    auto* line = static_cast<scene::Line2D*>(currentObject_);
    line->setLength(static_cast<float>(widthSlider_));
    // Height est locké à 0 pour les lignes, donc on ne fait rien avec heightSlider_
  }
}

void PropertiesPanel::onPosition3DChanged(float& value) {
  if (isUpdatingFromObject_ || !currentObject_ || !hasObject3D_)
    return;

  auto* obj3D = static_cast<scene::Object3D*>(currentObject_);

  // Détecter le début d'un drag slider : sauvegarder l'état initial
  if (!isSliderDragging_ && pendingSliderTransform_ == SliderTransformType::None) {
    sliderInitialPosition_ = obj3D->getPosition3D();
    isSliderDragging_ = true;
    pendingSliderTransform_ = SliderTransformType::Move;
  }

  obj3D->setPosition3D(glm::vec3(
      static_cast<float>(posXSlider_), static_cast<float>(posYSlider_), static_cast<float>(posZSlider_)));
}

void PropertiesPanel::onRotation3DChanged(float& value) {
  if (isUpdatingFromObject_ || !currentObject_ || !hasObject3D_)
    return;

  auto* obj3D = static_cast<scene::Object3D*>(currentObject_);

  // Détecter le début d'un drag slider : sauvegarder l'état initial
  if (!isSliderDragging_ && pendingSliderTransform_ == SliderTransformType::None) {
    sliderInitialRotation_ = obj3D->getRotation3D();
    isSliderDragging_ = true;
    pendingSliderTransform_ = SliderTransformType::Rotate;
  }

  // Convertir degrés → radians avant de set
  glm::vec3 rotDegrees(static_cast<float>(rotationXSlider_),
                       static_cast<float>(rotationYSlider_),
                       static_cast<float>(rotationZSlider_));
  obj3D->setRotation3D(glm::radians(rotDegrees));
}

void PropertiesPanel::onScale3DChanged(float& value) {
  if (isUpdatingFromObject_ || !currentObject_ || !hasObject3D_)
    return;

  auto* obj3D = static_cast<scene::Object3D*>(currentObject_);

  // Détecter le début d'un drag slider : sauvegarder l'état initial
  if (!isSliderDragging_ && pendingSliderTransform_ == SliderTransformType::None) {
    sliderInitialScale_ = obj3D->getScale3D();
    isSliderDragging_ = true;
    pendingSliderTransform_ = SliderTransformType::Scale;
  }

  obj3D->setScale3D(glm::vec3(static_cast<float>(scaleXSlider_),
                              static_cast<float>(scaleYSlider_),
                              static_cast<float>(scaleZSlider_)));
}

void PropertiesPanel::onMaterialChanged(float& value) {
  if (isUpdatingFromObject_ || !currentObject_ || !hasObject3D_)
    return;

  auto* obj3D = static_cast<scene::Object3D*>(currentObject_);
  obj3D->setShininess(static_cast<float>(shininessSlider_));
  obj3D->setReflectivity(static_cast<float>(reflectivitySlider_));  // ✅ NEW
}

void PropertiesPanel::onWireframeChanged(bool& value) {
  if (isUpdatingFromObject_ || !currentObject_ || !hasObject3D_)
    return;

  auto* obj3D = static_cast<scene::Object3D*>(currentObject_);
  obj3D->setWireframe(value);
}

void PropertiesPanel::onShowBoundsChanged(bool& value) {
  showBounds_ = value;
  // Le flag sera utilisé par le SelectionManager ou l'Application pour dessiner les bounds
}

void PropertiesPanel::handlePendingSliderCommand() {
  // Détecter la fin d'un drag slider : souris relâchée après avoir été pressée
  bool isMousePressed = ofGetMousePressed(0);

  if (isSliderDragging_) {
    // Attendre que la souris soit relâchée
    if (wasMousePressed_ && !isMousePressed) {
      // Fin du drag ! Enregistrer la commande
      if (history_ && sceneManager_ && currentObject_
          && pendingSliderTransform_ != SliderTransformType::None) {
        // Calculer le delta
        glm::vec3 delta(0.0f);
        glm::vec3 initialState(0.0f);
        glm::vec3 currentState(0.0f);
        editor::TransformType transformType;

        // Obtenir l'état actuel selon le type d'objet (2D ou 3D)
        if (hasObject3D_) {
          auto* obj3D = static_cast<scene::Object3D*>(currentObject_);

          switch (pendingSliderTransform_) {
          case SliderTransformType::Move:
            initialState = sliderInitialPosition_;
            currentState = obj3D->getPosition3D();
            delta = currentState - initialState;
            transformType = editor::TransformType::Move;
            break;

          case SliderTransformType::Rotate:
            initialState = sliderInitialRotation_;
            currentState = obj3D->getRotation3D();
            delta = currentState - initialState;
            transformType = editor::TransformType::Rotate;
            break;

          case SliderTransformType::Scale:
            initialState = sliderInitialScale_;
            currentState = obj3D->getScale3D();
            delta = currentState - initialState;
            transformType = editor::TransformType::Scale;
            break;

          default:
            break;
          }
        } else if (hasObject2D_) {
          auto* obj2D = static_cast<scene::Object2D*>(currentObject_);

          switch (pendingSliderTransform_) {
          case SliderTransformType::Move:
            initialState = sliderInitialPosition_;
            currentState = obj2D->getLocalPosition();
            delta = currentState - initialState;
            transformType = editor::TransformType::Move;
            break;

          case SliderTransformType::Rotate:
            initialState = sliderInitialRotation_;
            currentState = obj2D->getLocalRotation();
            delta = currentState - initialState;
            transformType = editor::TransformType::Rotate;
            break;

          case SliderTransformType::Scale:
            initialState = sliderInitialScale_;
            currentState = obj2D->getLocalScale();
            delta = currentState - initialState;
            transformType = editor::TransformType::Scale;
            break;

          default:
            break;
          }
        }

        // Enregistrer seulement si le delta est significatif
        if (glm::length(delta) > 0.001f) {
          std::vector<scene::SceneObject*> objects;
          objects.push_back(currentObject_);

          std::unordered_map<scene::SceneObject*, glm::vec3> initialStates;
          initialStates[currentObject_] = initialState;

          // ✅ Ajouter sceneManager_ pour éviter crash undo/redo
          auto cmd = std::make_unique<editor::TransformCommand>(
              transformType, *sceneManager_, objects, initialStates, delta);
          history_->record(std::move(cmd));
        }
      }

      // Réinitialiser les flags
      isSliderDragging_ = false;
      pendingSliderTransform_ = SliderTransformType::None;
    }
  }

  wasMousePressed_ = isMousePressed;
}

void PropertiesPanel::onVariantButtonPressed(int variantIndex) {
  if (!currentObject_ || !variantManager_) {
    return;
  }

  // Déterminer le type de mesh de l'objet
  std::string meshType = currentObject_->getTypeIcon();

  // Récupérer le variant
  const rendering::Variant* variant = variantManager_->getVariantByIndex(meshType, variantIndex);

  if (!variant) {
    ofLogWarning("PropertiesPanel") << "Variant index " << variantIndex << " not found for " << meshType;
    return;
  }

  // Appliquer le variant à l'objet (cast vers Object3D car variants ne s'appliquent qu'aux objets 3D/2D)
  if (auto* obj3D = dynamic_cast<scene::Object3D*>(currentObject_)) {
    variant->applyTo(obj3D);
    ofLogNotice("PropertiesPanel") << "Applied variant '" << variant->name << "' to "
                                   << currentObject_->getName();

    // Mettre à jour les sliders pour refléter les nouvelles valeurs
    updateProperties();
  }
}

} // namespace ui
