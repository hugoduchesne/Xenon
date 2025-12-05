#include "Application.h"

#include "editor/commands/CreateObjectCommand.h"
#include "editor/commands/DeleteObjectCommand.h"
#include "editor/commands/GroupCommand.h"
#include "editor/commands/UngroupCommand.h"
#include "primitives/3d/ImportedMesh3D.h"
#include "primitives/PrimitiveFactory.h"
#include "render/Material.h"
#include "render/TextureProcessor.h"
#include "scene/GroupNode.h"
#include "scene/Object2D.h"
#include "scene/Object3D.h"
#include "tools/RotateTool.h"
#include "tools/ScaleTool.h"
#include "tools/SelectTool.h"
#include "tools/TranslateTool.h"
#include "ui/PropertiesPanel.h"
#include "ui/RenderPanel.h"
#include "ui/SceneGraphPanel.h"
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
  ofBackground(50);

  // Activer la profondeur 3D
  ofEnableDepthTest();
  ofEnableAlphaBlending();

  // Créer le curseur "main" pour le pan (cache)
  handCursor_ = glfwCreateStandardCursor(GLFW_HAND_CURSOR);

  // Caméras déjà initialisées dans CameraManager::CameraManager()
  // Activer les contrôles souris par défaut
  cameraManager_.enableMouseInput();

  // Initialiser le renderer avec les 4 caméras
  std::array<scene::Camera*, 4> cameras = {cameraManager_.getCamera(0),
                                           cameraManager_.getCamera(1),
                                           cameraManager_.getCamera(2),
                                           cameraManager_.getCamera(3)};
  renderer_.setup(cameras, ofGetWidth(), ofGetHeight());

  // 1. Configuration des outils
  setupTools();

  // 2. Configuration des événements
  setupEventHandlers();

  // 3. Configuration de l'UI
  setupUI();

  // 4. Création de la scène de démonstration
  sceneFactory_.createDemoScene();

  // === DEMO: Textured 3D objects + procedural texture ===
  // 1) Generate procedural Perlin Noise texture and add to cache
  auto perlinNoise = render::TextureProcessor::generatePerlinNoise(
      512, 512,      // Size: 512x512
      8.0f,          // Scale: frequency of the noise
      6,             // Octaves: number of layers
      0.5f,          // Persistence: amplitude decay
      "ProceduralPerlinNoise");
  resourceCache_.addTexture("procedural:perlin", perlinNoise);

  // ✅ IMPORTANT: Rafraîchir la liste Assets pour que la texture apparaisse
  if (assetPanel_) {
    assetPanel_->refreshTextureList();
  }

  // 2) Create two 3D primitives and apply textures (via 2D plane proxies)
  auto spherePlane = primitives::PrimitiveFactory::createRectangle(140, 140, "SpherePlane");
  spherePlane->setPosition(glm::vec2(-150, 0));
  spherePlane->setTexture(perlinNoise);
  sceneManager_.addObject(std::move(spherePlane));

  auto cubePlane = primitives::PrimitiveFactory::createRectangle(140, 140, "CubePlane");
  cubePlane->setPosition(glm::vec2(150, 0));
  cubePlane->setTexture(perlinNoise);
  sceneManager_.addObject(std::move(cubePlane));

  ofLogNotice("Application") << "✅ Demo textures initialized (procedural Perlin noise)";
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
      // Tenter de caster vers Object2D (seul supporté pour l'instant)
      if (auto* obj2d = dynamic_cast<scene::Object2D*>(obj)) {
        obj2d->setTexture(tex);
        ofLogNotice("Application") << "✅ Texture '" << tex->getName() << "' appliquée à: " << obj->getName();
      } else {
        ofLogWarning("Application") << "⚠️  " << obj->getName() << " n'est pas un Object2D (texture ignorée)";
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
      // "Group" et "Ungroup" sont des actions, pas des outils
      if (toolName == "Group") {
        // Grouper via commande undo/redo
        auto selected = selectionManager_.getSelectedObjects();
        if (selected.size() >= 2) {
          auto cmd = std::make_unique<editor::GroupCommand>(
              groupManager_, sceneManager_, selectionManager_, selected);
          history_.execute(std::move(cmd));
        }
      } else if (toolName == "Ungroup") {
        // Dégrouper le groupe sélectionné (s'il y en a un)
        auto selected = selectionManager_.getSelectedObjects();
        if (selected.size() == 1) {
          auto* groupNode = dynamic_cast<scene::GroupNode*>(selected[0]);
          if (groupNode) {
            auto cmd = std::make_unique<editor::UngroupCommand>(
                groupManager_, sceneManager_, selectionManager_, groupNode);
            history_.execute(std::move(cmd));
          } else {
            ofLogWarning("Application") << "L'objet sélectionné n'est pas un groupe";
          }
        } else {
          ofLogWarning("Application") << "Sélectionnez un groupe pour dégrouper";
        }
      } else {
        toolManager_.setActiveTool(toolName);
      }
    });

    toolsPanel->setCreateObjectCallback([this](const std::string& objectType) {
      glm::vec2 centerPos(0, 0);
      sceneFactory_.createObject(objectType, centerPos);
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
      ofLogNotice("Application") << "Layout changé: " << layoutId;
    });

    // NOTE: Lighting callback supprimé du ToolsPanel - maintenant géré par RenderPanel
    // toolsPanel->setLightingCallback([this](bool enabled) {
    //   renderer_.setLightingEnabled(enabled);
    //   ofLogNotice("Application") << "Lighting " << (enabled ? "enabled" : "disabled");
    // });

    toolsPanel->setCameraControlCallback([this](const std::string& action, int value) {
      // Utiliser la caméra du viewport actif (celui sous la souris récemment)
      auto* targetCamera = cameraManager_.getCamera(activeViewportCameraIndex_);
      if (!targetCamera)
        return;

      if (action == "projection") {
        // Changer projection : 0=Perspective, 1=Orthographique
        if (value == 0) {
          targetCamera->setType(scene::CameraType::PERSPECTIVE);
          ofLogNotice("Application") << "Caméra " << targetCamera->getName() << " : Perspective";
        } else {
          targetCamera->setType(scene::CameraType::ORTHOGRAPHIC);
          ofLogNotice("Application") << "Caméra " << targetCamera->getName() << " : Orthographique";
        }
      } else if (action == "view") {
        // Changer vue : 0=Top, 1=Bottom, 2=Front, 3=Back, 4=Left, 5=Right
        auto* controller = cameraManager_.getController(activeViewportCameraIndex_);
        scene::CameraController::ViewPreset preset;
        switch (value) {
        case 0:
          preset = scene::CameraController::ViewPreset::Top;
          break;
        case 1:
          preset = scene::CameraController::ViewPreset::Bottom;
          break;
        case 2:
          preset = scene::CameraController::ViewPreset::Front;
          break;
        case 3:
          preset = scene::CameraController::ViewPreset::Back;
          break;
        case 4:
          preset = scene::CameraController::ViewPreset::Left;
          break;
        case 5:
          preset = scene::CameraController::ViewPreset::Right;
          break;
        default:
          preset = scene::CameraController::ViewPreset::Front;
          break;
        }
        controller->setViewPreset(preset);
        ofLogNotice("Application") << "Vue de " << targetCamera->getName() << " changée";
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

  // ✅ CORRECTION : Toujours permettre les contrôles caméra, sauf sur l'UI
  // La caméra ne devrait être désactivée que si la souris est sur l'UI
  // Les contrôles caméra (molette milieu, molette scroll) ne conflictent pas avec les outils
  if (isMouseOverUI(input.pos)) {
    cameraManager_.disableMouseInput();
  } else {
    cameraManager_.enableMouseInput();
  }

  // Si la souris est pressée et bouge, c'est un drag
  if (isMouseDown_ && (input.delta.x != 0.0f || input.delta.y != 0.0f)) {
    toolManager_.onMouseDrag(input.pos, worldPos, input.delta, readModifiers());
  } else {
    toolManager_.onMouseMove(worldPos, readModifiers());
  }

  lastMousePos_ = worldPos;
}

void Application::handleInputAction(const core::InputAction& action) {
  glm::vec2 worldPos = screenToWorld(inputManager_.getCurrentPosition());

  switch (action.action) {
  case core::Action::PrimaryAction:
    handlePrimarySelectAction(action, worldPos);
    break;

  case core::Action::Delete:
    handleDeleteAction();
    break;

  case core::Action::Undo:
    if (history_.canUndo()) {
      history_.undo();
      // IMPORTANT : Mettre à jour le PropertiesPanel après undo pour synchroniser les sliders
      auto* propertiesPanel = dynamic_cast<ui::PropertiesPanel*>(uiManager_.getPanel("Properties"));
      if (propertiesPanel) {
        propertiesPanel->updateProperties();
      }
    }
    break;

  case core::Action::Redo:
    if (history_.canRedo()) {
      history_.redo();
      // IMPORTANT : Mettre à jour le PropertiesPanel après redo pour synchroniser les sliders
      auto* propertiesPanel = dynamic_cast<ui::PropertiesPanel*>(uiManager_.getPanel("Properties"));
      if (propertiesPanel) {
        propertiesPanel->updateProperties();
      }
    }
    break;

  case core::Action::GroupSelectedObjects: {
    // Grouper via commande undo/redo
    auto selected = selectionManager_.getSelectedObjects();
    if (selected.size() >= 2) {
      auto cmd =
          std::make_unique<editor::GroupCommand>(groupManager_, sceneManager_, selectionManager_, selected);
      history_.execute(std::move(cmd));
    }
  } break;

  case core::Action::UngroupSelectedObjects: {
    // ✅ CORRECTION : Dégrouper le groupe sélectionné (Shift+G)
    auto selected = selectionManager_.getSelectedObjects();
    if (selected.size() == 1) {
      auto* groupNode = dynamic_cast<scene::GroupNode*>(selected[0]);
      if (groupNode) {
        auto cmd = std::make_unique<editor::UngroupCommand>(
            groupManager_, sceneManager_, selectionManager_, groupNode);
        history_.execute(std::move(cmd));
      } else {
        ofLogWarning("Application") << "L'objet sélectionné n'est pas un groupe";
      }
    } else {
      ofLogWarning("Application") << "Sélectionnez un seul groupe pour dégrouper";
    }
  } break;

  case core::Action::Focus:
    // Focus la caméra sur la sélection (touche 'f')
    focusOnSelection();
    break;

  case core::Action::ActivateSelectTool:
  case core::Action::ActivateTranslateTool:
  case core::Action::ActivateRotateTool:
  case core::Action::ActivateScaleTool:
    handleToolSelectionAction(action);
    break;

  default:
    break;
  }
}

void Application::handlePrimarySelectAction(const core::InputAction& action, const glm::vec2& worldPos) {
  if (action.state == core::ButtonState::Down) {
    isMouseDown_ = true;
    lastMousePos_ = worldPos;

    // Utiliser le picking 3D pour SelectTool
    glm::vec2 screenPos = inputManager_.getCurrentPosition();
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
    isMouseDown_ = false;
    toolManager_.onMouseUp(worldPos, action.mods);
  }
}

void Application::handleDeleteAction() {
  // Supprimer les objets sélectionnés via commande undo/redo
  std::vector<scene::SceneObject*> toDelete;
  for (auto* obj : selectionManager_.getSelection()) {
    toDelete.push_back(obj);
  }

  if (!toDelete.empty()) {
    auto cmd = std::make_unique<editor::DeleteObjectCommand>(sceneManager_, selectionManager_, toDelete);
    history_.execute(std::move(cmd));
  }
}

void Application::focusOnSelection() {
  auto selected = selectionManager_.getSelection();
  if (selected.empty()) {
    ofLogNotice("Application::focusOnSelection") << "Aucun objet sélectionné, focus annulé";
    return;
  }

  // Calculer bounding box englobante de tous les objets sélectionnés
  scene::Bounds3D bounds;
  for (auto* obj : selected) {
    // Cast vers Object3D car boundsWorld() est défini là
    auto* obj3D = dynamic_cast<scene::Object3D*>(obj);
    if (obj3D) {
      bounds.expandToInclude(obj3D->boundsWorld());
    }
  }

  // Vérifier que la bounding box est valide
  if (!bounds.isValid()) {
    ofLogWarning("Application::focusOnSelection") << "Bounds invalides, focus annulé";
    return;
  }

  // Focus la caméra du viewport actif (pas forcément la "caméra active" du CameraManager)
  scene::Camera* activeCamera = cameraManager_.getCamera(activeViewportCameraIndex_);
  scene::CameraController* activeController = cameraManager_.getController(activeViewportCameraIndex_);

  if (activeCamera && activeController) {
    activeCamera->focusOnBounds(bounds, 1.2f); // 20% padding

    // IMPORTANT : Synchroniser le contrôleur avec la nouvelle position de la caméra
    activeController->syncFromCamera();

    ofLogNotice("Application::focusOnSelection")
        << "Focus sur " << selected.size() << " objet(s) (caméra " << activeViewportCameraIndex_ << ")";
  } else {
    ofLogError("Application::focusOnSelection") << "Pas de caméra active";
  }
}

void Application::handleToolSelectionAction(const core::InputAction& action) {
  if (action.state != core::ButtonState::Down)
    return;

  switch (action.action) {
  case core::Action::ActivateSelectTool:
    toolManager_.setActiveTool("Select");
    break;
  case core::Action::ActivateTranslateTool:
    toolManager_.setActiveTool("Translate");
    break;
  case core::Action::ActivateRotateTool:
    toolManager_.setActiveTool("Rotate");
    break;
  case core::Action::ActivateScaleTool:
    toolManager_.setActiveTool("Scale");
    break;
  default:
    break;
  }
}

// === Utilitaires ===

glm::vec2 Application::screenToWorld(const glm::vec2& screenPos) {
  // Ray casting 3D : on projette un rayon depuis la caméra à travers le pixel de la souris
  // et on trouve l'intersection avec le plan Z=0 (où vivent les objets 2D)

  auto* camera = cameraManager_.getActiveCameraAsOF();

  // 1. Obtenir le rayon depuis la caméra
  glm::vec3 nearPoint = camera->screenToWorld(glm::vec3(screenPos.x, screenPos.y, 0));
  glm::vec3 farPoint = camera->screenToWorld(glm::vec3(screenPos.x, screenPos.y, 1));

  glm::vec3 rayDir = glm::normalize(farPoint - nearPoint);
  glm::vec3 rayOrigin = nearPoint;

  // 2. Intersection avec le plan Z=0
  // Équation du plan : Z = 0
  // Équation du rayon : P = rayOrigin + t * rayDir
  // On résout : rayOrigin.z + t * rayDir.z = 0

  if (std::abs(rayDir.z) < 0.0001f) {
    // Rayon parallèle au plan, pas d'intersection (ne devrait pas arriver en pratique)
    return glm::vec2(rayOrigin.x, rayOrigin.y);
  }

  float t = -rayOrigin.z / rayDir.z;
  glm::vec3 intersection = rayOrigin + t * rayDir;

  return glm::vec2(intersection.x, intersection.y);
}

bool Application::isMouseOverUI(const glm::vec2& mousePos) const noexcept {
  // Vérifier si la souris est sur les panneaux UI
  // Les panneaux sont généralement en haut à gauche et droite

  // Panneau Tools (en haut à gauche)
  if (mousePos.x >= 10 && mousePos.x <= 210 && mousePos.y >= 10 && mousePos.y <= 310) {
    return true;
  }

  // Panneau Properties (en haut à droite)
  if (mousePos.x >= 774 && mousePos.x <= 1014 && mousePos.y >= 10 && mousePos.y <= 410) {
    return true;
  }

  // Zone d'info en bas (éviter les clics sur le texte)
  if (mousePos.y >= ofGetHeight() - 40) {
    return true;
  }

  return false;
}

bool Application::isUsingGizmo(const glm::vec2& worldPos) const noexcept {
  // Vérifier si on est en train d'utiliser un outil avec gizmo
  std::string activeTool = toolManager_.getActiveToolName();
  return (activeTool == "Translate" || activeTool == "Rotate" || activeTool == "Scale")
         && selectionManager_.hasSelection();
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
