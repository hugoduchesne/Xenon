#include "Application.h"

#include "editor/commands/CreateObjectCommand.h"
#include "primitives/3d/ImportedMesh3D.h"
#include "primitives/PrimitiveFactory.h"
#include "render/TextureProcessor.h"
#include "scene/DemoScene.h"
#include "scene/GroupNode.h"
#include "scene/Object2D.h"
#include "tools/SelectTool.h"
#include "tools/TranslateTool.h"
#include "tools/RotateTool.h"
#include "tools/ScaleTool.h"
#include "ui/PropertiesPanel.h"
#include "ui/ToolsPanel.h"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>

Application::Application()
    : eventSystem_()
    , inputManager_(eventSystem_)
    , sceneManager_()
    , selectionManager_()
    , sceneFactory_(sceneManager_, selectionManager_)
    , groupManager_(sceneManager_, selectionManager_)
    , toolManager_()
    , cameraManager_()
    , renderer_()
    , handCursor_(nullptr)
    , isPanning_(false) {}

void Application::setup() {
  ofSetWindowTitle("Xenon - 3D Scene Editor");
  ofSetFrameRate(60);
  // ✅ Don't set background here - let the renderer handle it (skybox or bgColor)
  // ofBackground(50);
  ofEnableDepthTest();
  ofEnableAlphaBlending();

  // Cursor for panning
  handCursor_ = glfwCreateStandardCursor(GLFW_HAND_CURSOR);

  // Setup cameras
  cameraManager_.enableMouseInput();
  std::array<scene::Camera*, 4> cameras = {
      cameraManager_.getCamera(0), cameraManager_.getCamera(1),
      cameraManager_.getCamera(2), cameraManager_.getCamera(3)};
  renderer_.setup(cameras, ofGetWidth(), ofGetHeight());

  // Initialize EditorActions
  editorActions_ = std::make_unique<EditorActions>(
      sceneManager_, selectionManager_, groupManager_, toolManager_,
      cameraManager_, history_, uiManager_, activeViewportCameraIndex_);

  // Setup subsystems
  setupTools();
  setupEventHandlers();
  setupUI();

  // Create demo scene
  scene::DemoScene::create(sceneManager_, sceneFactory_, resourceCache_);
  
  // Load skybox cubemaps (2 different environments)
  // Cubemap 0: Atlas format (horizontal cross)
  if (renderer_.loadCubemapFromAtlas(ofToDataPath("skybox/daylight.png"), 0)) {
    ofLogNotice("Application") << "✅ Cubemap 0 chargé: daylight.png (atlas)";
  } else {
    ofLogWarning("Application") << "⚠️ Impossible de charger cubemap 0 (fichier manquant ?)";
  }
  
  // Cubemap 1: 6 separate files
  std::string skyboxDir = ofToDataPath("skybox/");
  if (renderer_.loadCubemap(
      skyboxDir + "posx.jpg",  // Right (+X)
      skyboxDir + "negx.jpg",  // Left (-X)
      skyboxDir + "posy.jpg",  // Top (+Y)
      skyboxDir + "negy.jpg",  // Bottom (-Y)
      skyboxDir + "posz.jpg",  // Front (+Z)
      skyboxDir + "negz.jpg",  // Back (-Z)
      1)) {
    ofLogNotice("Application") << "✅ Cubemap 1 chargé: 6 fichiers séparés (posx, negx, etc.)";
  } else {
    ofLogWarning("Application") << "⚠️ Cubemap 1 non trouvé (optionnel)";
  }
  
  // Refresh asset panel texture list
  if (assetPanel_) {
    assetPanel_->refreshTextureList();
  }
}

void Application::setupTools() {
  // Enregistrer les outils avec accès à la caméra et à l'historique
  auto selectTool = std::make_unique<tools::SelectTool>(selectionManager_, sceneManager_);
  selectTool->setCamera(cameraManager_.getActiveCameraAsOF());
  selectTool->setViewportManager(&renderer_.getViewportManager()); // Pour picking multi-view
  selectTool->setHistory(&history_);
  toolManager_.registerTool(std::move(selectTool));

  auto translateTool = std::make_unique<tools::TranslateTool>(selectionManager_);
  translateTool->setCamera(cameraManager_.getActiveCameraAsOF());
  translateTool->setHistory(&history_);
  translateTool->setSceneManager(&sceneManager_);
  toolManager_.registerTool(std::move(translateTool));

  auto rotateTool = std::make_unique<tools::RotateTool>(selectionManager_);
  rotateTool->setCamera(cameraManager_.getActiveCameraAsOF());
  rotateTool->setHistory(&history_);
  rotateTool->setSceneManager(&sceneManager_);
  toolManager_.registerTool(std::move(rotateTool));

  auto scaleTool = std::make_unique<tools::ScaleTool>(selectionManager_);
  scaleTool->setCamera(cameraManager_.getActiveCameraAsOF());
  scaleTool->setHistory(&history_);
  scaleTool->setSceneManager(&sceneManager_);
  toolManager_.registerTool(std::move(scaleTool));

  // Activer l'outil de sélection par défaut
  toolManager_.setActiveTool("Select");
}

void Application::setupEventHandlers() {
  // Événements de pointeur (mouvement souris)
  eventConnections_.push_back(eventSystem_.subscribe<core::PointerInput>(
      [this](const core::PointerInput& input) { handlePointerInput(input); },
      core::EventSystem::Phase::Early));

  // Événements d'actions (clics, touches)
  eventConnections_.push_back(eventSystem_.subscribe<core::InputAction>(
      [this](const core::InputAction& action) { handleInputAction(action); },
      core::EventSystem::Phase::Early));
}

void Application::setupUI() {
  uiManager_.setup();

  // Créer et initialiser l'AssetPanel avec le ResourceCache
  assetPanel_ = std::make_shared<ui::AssetPanel>(220, 10, 200, 400);
  assetPanel_->setupWithCache(resourceCache_);
  assetPanel_->setup();

  // Callback : appliquer texture sur objets sélectionnés
  assetPanel_->setTextureSelectCallback([this](std::shared_ptr<render::Texture> tex) {
    auto selected = selectionManager_.getSelectedObjects();
    if (selected.empty()) {
      ofLogWarning("Application") << "Aucun objet sélectionné pour appliquer la texture";
      return;
    }

    for (auto* obj : selected) {
      // Support Object2D
      if (auto* obj2d = dynamic_cast<scene::Object2D*>(obj)) {
        obj2d->setTexture(tex);
        ofLogNotice("Application") << "✅ Texture '" << tex->getName() << "' appliquée à (2D): " << obj->getName();
      } 
      // Support Object3D (Cube3D, Sphere3D, etc.)
      else if (auto* obj3d = dynamic_cast<scene::Object3D*>(obj)) {
        obj3d->setTexture(tex);
        ofLogNotice("Application") << "✅ Texture '" << tex->getName() << "' appliquée à (3D): " << obj->getName();
      } 
      else {
        ofLogWarning("Application") << "⚠️  " << obj->getName() << " ne supporte pas les textures";
      }
    }
  });

  // ✨ Callback appelé après l'import d'une texture (génération des filtres)
  assetPanel_->setTextureImportedCallback([this](std::shared_ptr<render::Texture> texture) {
    if (!texture || texture->getPath().empty()) {
      return; // Skip procedural textures
    }

    ofLogNotice("Application") << "🎨 Génération des filtres pour: " << texture->getName();

    // Lire les pixels de la texture
    ofPixels pix;
    texture->getOFTexture().readToPixels(pix);

    // Créer les 4 versions filtrées
    ofPixels gray = render::TextureProcessor::applyFilter(pix, render::ImageFilterType::Grayscale);
    ofPixels sepia = render::TextureProcessor::applyFilter(pix, render::ImageFilterType::Sepia);
    ofPixels inverted = render::TextureProcessor::applyFilter(pix, render::ImageFilterType::Invert);
    ofPixels toned = render::TextureProcessor::toneMapReinhard(pix, 1.2f);

    // Helper pour créer une texture depuis des pixels
    auto makeTex = [&](const ofPixels& p, const std::string& suffix) {
      auto t = std::make_shared<render::Texture>();
      ofTexture& oftex = t->getMutableOFTexture();
      oftex.allocate(p);
      t->setName(texture->getName() + "_" + suffix);
      resourceCache_.addTexture(texture->getPath() + "::" + suffix, t);
    };

    makeTex(gray, "grayscale");
    makeTex(sepia, "sepia");
    makeTex(inverted, "invert");
    makeTex(toned, "tonemap");

    ofLogNotice("Application") << "✅ 4 filtres générés: grayscale, sepia, invert, tonemap";
  });

  // Callback : créer un ImportedMesh3D depuis un modèle importé
  assetPanel_->setModelSelectCallback(
      [this](std::shared_ptr<std::vector<render::MeshData>> meshes, const std::string& path) {
        // Extraire nom du fichier
        size_t lastSlash = path.find_last_of("/\\");
        std::string fileName = (lastSlash != std::string::npos) ? path.substr(lastSlash + 1) : path;

        // Créer l'objet ImportedMesh3D
        auto importedMesh = std::make_unique<scene::ImportedMesh3D>(fileName);
        importedMesh->loadFromMeshData(*meshes);

        // Définir une couleur visible (gris clair) et position
        importedMesh->setColor(ofColor(200, 200, 200, 255));
        importedMesh->setPosition(glm::vec3(0.0f, 0.0f, 0.0f));

        auto bounds = importedMesh->boundsLocal();
        glm::vec3 size = bounds.max - bounds.min;
        ofLogNotice("Application") << "✅ ImportedMesh3D créé: " << fileName << " (" << meshes->size()
                                   << " mesh(es), dimensions: " << size.x << "x" << size.y << "x" << size.z
                                   << ")";

        // Ajouter à la scène via commande undo/redo
        auto cmd = std::make_unique<editor::CreateObjectCommand>(sceneManager_, std::move(importedMesh));
        history_.execute(std::move(cmd));
      });

  // Callback : créer une grille d'image (échantillonnage)
  assetPanel_->setImageGridCallback(
      [this](std::shared_ptr<render::Texture> texture, int rows, int cols, float spacing) {
        ofLogNotice("Application") << "🎨 Création grille " << rows << "x" << cols << " depuis "
                                   << texture->getName();

        // Échantillonner l'image avec GridSampler
        sampling::GridSettings gridSettings;
        gridSettings.rows = rows;
        gridSettings.cols = cols;
        gridSettings.spacing = spacing;

        // Récupérer les pixels de la texture
        ofPixels pixels;
        texture->getOFTexture().readToPixels(pixels);

        auto samples = sampling::GridSampler::sample(pixels, gridSettings);

        if (samples.empty()) {
          ofLogError("Application") << "❌ Échec échantillonnage grille";
          return;
        }

        // Calculer taille tuile + layout
        auto [tileWidth, tileHeight] =
            sampling::GridSampler::calculateTileSize(texture->getWidth(), texture->getHeight(), gridSettings);

        // Générer Rectangle2D pour chaque tuile
        for (const auto& sample : samples) {
          std::string name =
              texture->getName() + "_" + std::to_string(sample.row) + "_" + std::to_string(sample.col);
          auto rect = std::make_unique<scene::Rectangle2D>(tileWidth, tileHeight, name);

          // Position dans la grille (avec espacement)
          float x =
              sample.col * (tileWidth + spacing) - (cols * (tileWidth + spacing)) / 2.0f + tileWidth / 2.0f;
          float y = sample.row * (tileHeight + spacing) - (rows * (tileHeight + spacing)) / 2.0f
                    + tileHeight / 2.0f;
          rect->setPosition(glm::vec2(x, y));

          // Créer une texture pour cette tuile
          auto tileTexture = std::make_shared<render::Texture>();
          ofTexture& tex = tileTexture->getMutableOFTexture();
          tex.allocate(sample.pixels);
          tileTexture->setName(name);
          rect->setTexture(tileTexture);

          // Ajouter à la scène via commande
          auto cmd = std::make_unique<editor::CreateObjectCommand>(sceneManager_, std::move(rect));
          history_.execute(std::move(cmd));
        }

        ofLogNotice("Application") << "✅ Grille créée: " << samples.size() << " rectangles";
      });

  // Ajouter l'AssetPanel au UIManager
  uiManager_.addPanel(assetPanel_);

  // Créer et initialiser l'ExportPanel
  exportPanel_ = std::make_shared<ui::ExportPanel>(430, 10);
  exportPanel_->setup();

  // Callback : exporter séquence
  exportPanel_->setExportCallback([this](render::SequenceSettings settings) {
    ofLogNotice("Application") << "🎬 Début export séquence...";
    exportPanel_->setExporting(true);

    // Progress callback
    sequenceExporter_.setProgressCallback([this](int current, int total) {
      exportPanel_->updateProgress(current, total);
      ofLogVerbose("Application") << "📸 Frame " << current << "/" << total;
    });

    // Fonction d'update de la scène (pour l'instant : vide, scène statique)
    auto updateScene = [this](int frame) {
      // TODO (Feature future): Appliquer keyframes + interpolation
      // Pour l'instant : scène statique répétée
    };

    // Fonction de rendu (dessine la scène avec la caméra active)
    auto renderFunc = [this]() {
      renderer_.renderSceneForExport(sceneManager_, activeViewportCameraIndex_, backgroundColor_);
    };

    // Lancer l'export (bloquant pour l'instant)
    bool success = sequenceExporter_.exportSequence(settings, updateScene, renderFunc);

    // Fin export
    exportPanel_->setExporting(false);
    exportPanel_->resetProgress();

    if (success) {
      ofLogNotice("Application") << "✅ Export séquence terminé: " << settings.outputDir;
    } else {
      ofLogError("Application") << "❌ Échec export séquence";
    }
  });

  // Ajouter l'ExportPanel au UIManager
  uiManager_.addPanel(exportPanel_);

  // Créer et initialiser le CompositeShapesPanel
  compositeShapesPanel_ =
      std::make_shared<ui::CompositeShapesPanel>(sceneManager_, selectionManager_, groupManager_, history_);
  compositeShapesPanel_->setup();

  // Ajouter le CompositeShapesPanel au UIManager
  uiManager_.addPanel(compositeShapesPanel_);

  // Créer et initialiser le RenderPanel (contrôle de l'éclairage et des shaders)
  renderPanel_ = std::make_shared<ui::RenderPanel>(ofGetWidth() - 210, 10, &renderer_);
  renderPanel_->setup();

  // Ajouter le RenderPanel au UIManager
  uiManager_.addPanel(renderPanel_);

  // Connecter les callbacks du ToolsPanel
  auto* toolsPanel = dynamic_cast<ui::ToolsPanel*>(uiManager_.getPanel("Tools"));
  if (toolsPanel) {
    toolsPanel->setToolCallback([this](const std::string& toolName) {
      if (toolName == "Group") {
        editorActions_->groupSelection();
      } else if (toolName == "Ungroup") {
        editorActions_->ungroupSelection();
      } else {
        editorActions_->activateTool(toolName);
      }
    });

    toolsPanel->setCreateObjectCallback([this](const std::string& objectType) {
      sceneFactory_.createObject(objectType, glm::vec2(0, 0));
    });

    toolsPanel->setLayoutCallback([this](int layoutId) {
      render::ViewportManager::Layout layout;
      switch (layoutId) {
      case 0:
        layout = render::ViewportManager::Layout::Single;
        break;
      case 1:
        layout = render::ViewportManager::Layout::Quad;
        break;
      case 2:
        layout = render::ViewportManager::Layout::VerticalSplit;
        break;
      case 3:
        layout = render::ViewportManager::Layout::HorizontalSplit;
        break;
      default:
        layout = render::ViewportManager::Layout::Quad;
        break;
      }
      renderer_.setLayout(layout);
    });

    toolsPanel->setCameraControlCallback([this](const std::string& action, int value) {
      auto* targetCamera = cameraManager_.getCamera(activeViewportCameraIndex_);
      if (!targetCamera) return;

      if (action == "projection") {
        targetCamera->setType(value == 0 ? scene::CameraType::PERSPECTIVE : scene::CameraType::ORTHOGRAPHIC);
      } else if (action == "view") {
        auto* controller = cameraManager_.getController(activeViewportCameraIndex_);
        scene::CameraController::ViewPreset preset = scene::CameraController::ViewPreset::Front;
        switch (value) {
        case 0: preset = scene::CameraController::ViewPreset::Top; break;
        case 1: preset = scene::CameraController::ViewPreset::Bottom; break;
        case 2: preset = scene::CameraController::ViewPreset::Front; break;
        case 3: preset = scene::CameraController::ViewPreset::Back; break;
        case 4: preset = scene::CameraController::ViewPreset::Left; break;
        case 5: preset = scene::CameraController::ViewPreset::Right; break;
        }
        controller->setViewPreset(preset);
      }
    });
  }

  // Connecter le PropertiesPanel
  auto* propertiesPanel = dynamic_cast<ui::PropertiesPanel*>(uiManager_.getPanel("Properties"));
  if (propertiesPanel) {
    propertiesPanel->setSelectionManager(&selectionManager_);
    propertiesPanel->setToolManager(&toolManager_);
    propertiesPanel->setHistory(&history_);
    propertiesPanel->setSceneManager(&sceneManager_);
    propertiesPanel->setVariantManager(&variantManager_);
    propertiesPanel->setBgColorCallback([this](const ofColor& color) { backgroundColor_ = color; });
  }

  // Configurer la caméra dans SceneManager et ToolManager
  sceneManager_.setCamera(cameraManager_.getActiveCameraAsOF());
  toolManager_.setCamera(cameraManager_.getActiveCameraAsOF());

  // Connecter le SceneGraphPanel (désactivé pour l'instant - voir UIManager.cpp ligne 176)
  // auto* sceneGraphPanel = dynamic_cast<ui::SceneGraphPanel*>(uiManager_.getPanel("Scene Graph"));
  // if (sceneGraphPanel) {
  //   sceneGraphPanel->setSceneManager(&sceneManager_);
  //   sceneGraphPanel->setSelectionManager(&selectionManager_);
  //   sceneGraphPanel->setSelectionCallback([this](scene::SceneObject* obj) {
  //     if (obj) {
  //       selectionManager_.select(obj);
  //     }
  //   });
  // }
}

void Application::update() {
  float dt = ofGetLastFrameTime();

  // 1. Mise à jour des caméras
  cameraManager_.update(dt);

  // 2. Mise à jour de la scène
  sceneManager_.update(dt);

  // 3. Mise à jour de l'outil actif
  toolManager_.update(dt);

  // 4. Mise à jour de l'UI
  uiManager_.update();

  // 5. Mise à jour du Live Recording (capture frame si nécessaire)
  if (sequenceExporter_.isExporting()) {
    auto renderFunc = [this]() {
      renderer_.renderSceneForExport(sceneManager_, activeViewportCameraIndex_, backgroundColor_);
    };
    sequenceExporter_.updateLiveRecording(dt, renderFunc);

    // Si l'enregistrement vient de se terminer, réinitialiser l'UI
    if (!sequenceExporter_.isExporting()) {
      exportPanel_->setExporting(false);
      exportPanel_->resetProgress();
    }
  }

  // 6. Traitement des événements d'entrée
  inputManager_.flush(false, false);

  // 7. Pompage des événements
  eventSystem_.pumpEarly();
  eventSystem_.pumpLate();
}

void Application::draw() {
  renderer_.render(sceneManager_, selectionManager_, toolManager_, uiManager_, backgroundColor_);
}

void Application::exit() {
  // Nettoyage du curseur GLFW
  if (handCursor_) {
    glfwDestroyCursor(static_cast<GLFWcursor*>(handCursor_));
    handCursor_ = nullptr;
  }
}

// === Événements OpenFrameworks ===

void Application::keyPressed(int key) {
  inputManager_.onKey(key, true);
}

void Application::keyReleased(int key) {
  inputManager_.onKey(key, false);
}

void Application::mouseMoved(int x, int y) {
  inputManager_.onPointerMove(glm::vec2(x, y));
}

void Application::mouseDragged(int x, int y, int button) {
  // Lire modificateurs
  auto mods = readModifiers();

  // Détecter quel viewport est sous la souris
  auto* viewport = renderer_.getViewportManager().getViewportAt(x, y);
  if (viewport && viewport->camera) {
    // Trouver l'index de cette caméra et utiliser son contrôleur
    for (int i = 0; i < 4; ++i) {
      if (cameraManager_.getCamera(i) == viewport->camera) {
        cameraManager_.getController(i)->onMouseDragged(x, y, button, mods.ctrl, mods.shift);

        // ✅ Changer le curseur en "main" si le pan est actif (et pas déjà changé)
        if (cameraManager_.getController(i)->isPanning() && !isPanning_) {
          auto* glfwWindow = dynamic_cast<ofAppGLFWWindow*>(ofGetWindowPtr());
          if (glfwWindow && handCursor_) {
            void* window = glfwWindow->getGLFWWindow();
            if (window) {
              glfwSetCursor(static_cast<GLFWwindow*>(window), static_cast<GLFWcursor*>(handCursor_));
              isPanning_ = true;
            }
          }
        }
        break;
      }
    }
  }

  inputManager_.onPointerMove(glm::vec2(x, y));

  // ✅ AJOUT : Transmettre le drag aux outils (Move, Rotate, Scale)
  if (isMouseDown_) {
    glm::vec2 screenPos(x, y);
    glm::vec2 worldPos = screenToWorld(screenPos);
    glm::vec2 delta = worldPos - lastMousePos_;
    toolManager_.onMouseDrag(screenPos, worldPos, delta, mods);
    lastMousePos_ = worldPos;
  }
}

void Application::mousePressed(int x, int y, int button) {
  // Lire modificateurs
  auto mods = readModifiers();

  // Détecter quel viewport est sous la souris et marquer comme actif
  auto* viewport = renderer_.getViewportManager().getViewportAt(x, y);
  if (viewport && viewport->camera) {
    // Trouver l'index de cette caméra et utiliser son contrôleur
    for (int i = 0; i < 4; ++i) {
      if (cameraManager_.getCamera(i) == viewport->camera) {
        activeViewportCameraIndex_ = i; // Tracker la caméra active
        cameraManager_.getController(i)->onMousePressed(x, y, button, mods.ctrl, mods.shift);

        // ✅ IMPORTANT : Mettre à jour la caméra de tous les outils pour le gizmo
        ofLogNotice("Application") << "Mise à jour caméra des outils - viewport " << i;
        toolManager_.setCamera(viewport->camera);

        break;
      }
    }
  }

  // Transmettre au InputManager
  inputManager_.onMouseButton(button, true);

  // ✅ AJOUT : Appeler directement onMouseDown pour les outils (pour gizmo)
  // Cela contourne le système d'événements qui peut être trop lent
  glm::vec2 screenPos(x, y);
  glm::vec2 worldPos = screenToWorld(screenPos);
  toolManager_.onMouseDown(screenPos, worldPos, mods);
}

void Application::mouseReleased(int x, int y, int button) {
  inputManager_.onMouseButton(button, false);

  // ✅ Restaurer le curseur si le pan vient de se terminer (bouton milieu relâché)
  if (button == 1 && isPanning_) {
    // Restaurer le curseur de l'outil actif
    auto* glfwWindow = dynamic_cast<ofAppGLFWWindow*>(ofGetWindowPtr());
    if (glfwWindow) {
      void* window = glfwWindow->getGLFWWindow();
      if (window) {
        // Récupérer le curseur de l'outil actif depuis ToolManager
        auto* activeTool = toolManager_.getActiveTool();
        if (activeTool) {
          int glfwCursorType = GLFW_ARROW_CURSOR;
          switch (activeTool->getCursorType()) {
          case tools::CursorType::Arrow:
            glfwCursorType = GLFW_ARROW_CURSOR;
            break;
          case tools::CursorType::Hand:
            glfwCursorType = GLFW_HAND_CURSOR;
            break;
          case tools::CursorType::Move:
            glfwCursorType = GLFW_RESIZE_ALL_CURSOR;
            break;
          case tools::CursorType::Crosshair:
            glfwCursorType = GLFW_CROSSHAIR_CURSOR;
            break;
          case tools::CursorType::ResizeDiagonal:
            glfwCursorType = GLFW_RESIZE_NWSE_CURSOR;
            break;
          }
          auto* cursor = glfwCreateStandardCursor(glfwCursorType);
          glfwSetCursor(static_cast<GLFWwindow*>(window), static_cast<GLFWcursor*>(cursor));
          // Note: pas de glfwDestroyCursor ici car le ToolManager gère les curseurs
        }
      }
    }
    isPanning_ = false;
  }
}

void Application::mouseScrolled(int x, int y, float scrollX, float scrollY) {
  // Détecter quel viewport est sous la souris
  auto* viewport = renderer_.getViewportManager().getViewportAt(x, y);
  if (viewport && viewport->camera) {
    // Trouver l'index de cette caméra et utiliser son contrôleur
    for (int i = 0; i < 4; ++i) {
      if (cameraManager_.getCamera(i) == viewport->camera) {
        cameraManager_.getController(i)->onMouseScrolled(scrollY);
        break;
      }
    }
  }

  inputManager_.onScroll(scrollY);
}

void Application::mouseEntered(int x, int y) {
  inputManager_.onPointerEnter(glm::vec2(x, y));
}

void Application::mouseExited(int x, int y) {
  inputManager_.onPointerExit(glm::vec2(x, y));
}

void Application::windowResized(int w, int h) {
  renderer_.resize(w, h);
  eventSystem_.postLate(core::ViewportResized{glm::ivec2(w, h)});
}

void Application::dragEvent(ofDragInfo dragInfo) {
  // Drag & drop de fichiers
}

void Application::gotMessage(ofMessage msg) {
  // Messages système
}

// === Gestion des Événements ===

void Application::handlePointerInput(const core::PointerInput& input) {
  glm::vec2 worldPos = screenToWorld(input.pos);

  // Disable camera controls when over UI
  if (isMouseOverUI(input.pos)) {
    cameraManager_.disableMouseInput();
  } else {
    cameraManager_.enableMouseInput();
  }

  // Forward drag/move to tools
  if (isMouseDown_ && (input.delta.x != 0.0f || input.delta.y != 0.0f)) {
    toolManager_.onMouseDrag(input.pos, worldPos, input.delta, readModifiers());
  } else {
    toolManager_.onMouseMove(worldPos, readModifiers());
  }

  lastMousePos_ = worldPos;
}

void Application::handleInputAction(const core::InputAction& action) {
  glm::vec2 worldPos = screenToWorld(inputManager_.getCurrentPosition());
  glm::vec2 screenPos = inputManager_.getCurrentPosition();

  // Delegate to EditorActions
  editorActions_->handleInputAction(action, worldPos, screenPos);
  
  // Track mouse state for drag events
  if (action.action == core::Action::PrimaryAction) {
    if (action.state == core::ButtonState::Down) {
      isMouseDown_ = true;
      lastMousePos_ = worldPos;
    } else if (action.state == core::ButtonState::Up) {
      isMouseDown_ = false;
    }
  }
}

// === Utilitaires ===

glm::vec2 Application::screenToWorld(const glm::vec2& screenPos) {
  auto* camera = cameraManager_.getActiveCameraAsOF();

  glm::vec3 nearPoint = camera->screenToWorld(glm::vec3(screenPos.x, screenPos.y, 0));
  glm::vec3 farPoint = camera->screenToWorld(glm::vec3(screenPos.x, screenPos.y, 1));

  glm::vec3 rayDir = glm::normalize(farPoint - nearPoint);
  glm::vec3 rayOrigin = nearPoint;

  if (std::abs(rayDir.z) < 0.0001f) {
    return glm::vec2(rayOrigin.x, rayOrigin.y);
  }

  float t = -rayOrigin.z / rayDir.z;
  glm::vec3 intersection = rayOrigin + t * rayDir;

  return glm::vec2(intersection.x, intersection.y);
}

bool Application::isMouseOverUI(const glm::vec2& mousePos) const noexcept {
  // Panneau Tools (en haut à gauche)
  if (mousePos.x >= 10 && mousePos.x <= 210 && mousePos.y >= 10 && mousePos.y <= 310) {
    return true;
  }

  // Panneau Properties (en haut à droite)
  if (mousePos.x >= 774 && mousePos.x <= 1014 && mousePos.y >= 10 && mousePos.y <= 410) {
    return true;
  }

  // Zone d'info en bas
  if (mousePos.y >= ofGetHeight() - 40) {
    return true;
  }

  return false;
}

core::Modifiers Application::readModifiers() const noexcept {
  core::Modifiers mods;
  mods.shift = ofGetKeyPressed(OF_KEY_SHIFT);
  mods.ctrl = ofGetKeyPressed(OF_KEY_CONTROL);
  mods.alt = ofGetKeyPressed(OF_KEY_ALT);
#if defined(TARGET_OSX)
  mods.super = ofGetKeyPressed(OF_KEY_COMMAND);
#else
  mods.super = ofGetKeyPressed(OF_KEY_SUPER);
#endif
  return mods;
}
