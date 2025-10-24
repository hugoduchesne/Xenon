/**
 * @file CompositeShapesPanel.cpp
 * @brief Implémentation de CompositeShapesPanel.
 */

#include "CompositeShapesPanel.h"

#include "editor/commands/GroupCommand.h"
#include "ofLog.h"

namespace ui {

CompositeShapesPanel::CompositeShapesPanel(scene::SceneManager& sceneManager,
                                           scene::SelectionManager& selectionManager,
                                           scene::GroupManager& groupManager,
                                           editor::History& history)
    : UIPanel("Formes Composées", ofGetWidth() - 630, 10, 200, 400)
    , sceneManager_(sceneManager)
    , selectionManager_(selectionManager)
    , groupManager_(groupManager)
    , history_(history) {}

void CompositeShapesPanel::setup() {
  guiPanel_.setup("Composite Shapes", "", bounds_.x, bounds_.y);
  guiPanel_.setSize(bounds_.width, bounds_.height);

  // --- Creation Buttons ---
  houseBtn_.setup("🏠 House");
  houseBtn_.addListener(this, &CompositeShapesPanel::onCreateHouse);
  guiPanel_.add(&houseBtn_);

  treeBtn_.setup("🌲 Tree");
  treeBtn_.addListener(this, &CompositeShapesPanel::onCreateTree);
  guiPanel_.add(&treeBtn_);

  stickmanBtn_.setup("😊 Stickman");
  stickmanBtn_.addListener(this, &CompositeShapesPanel::onCreateStickman);
  guiPanel_.add(&stickmanBtn_);

  carBtn_.setup("🚗 Car");
  carBtn_.addListener(this, &CompositeShapesPanel::onCreateCar);
  guiPanel_.add(&carBtn_);

  flowerBtn_.setup("🌸 Flower");
  flowerBtn_.addListener(this, &CompositeShapesPanel::onCreateFlower);
  guiPanel_.add(&flowerBtn_);

  // --- Options ---
  autoGroupParam_.set("Auto-group", true);
  guiPanel_.add(autoGroupParam_);
  guiPanel_.minimize();

  ofLogNotice("CompositeShapesPanel") << "✅ Panel initialized";
}

void CompositeShapesPanel::draw() {
  guiPanel_.draw();
}

void CompositeShapesPanel::onCreateHouse() {
  if (ignoreFirstClickHouse_) {
    ignoreFirstClickHouse_ = false;
    return;
  }

  createAndGroup("Maison", [this]() {
    return scene::CompositeShapeFactory::createHouse(sceneManager_, glm::vec3(0, 0, 0), 1.0f);
  });
}

void CompositeShapesPanel::onCreateTree() {
  if (ignoreFirstClickTree_) {
    ignoreFirstClickTree_ = false;
    return;
  }

  createAndGroup("Arbre", [this]() {
    return scene::CompositeShapeFactory::createTree(sceneManager_, glm::vec3(0, 0, 0), 1.0f);
  });
}

void CompositeShapesPanel::onCreateStickman() {
  if (ignoreFirstClickStickman_) {
    ignoreFirstClickStickman_ = false;
    return;
  }

  createAndGroup("Bonhomme", [this]() {
    return scene::CompositeShapeFactory::createStickman(sceneManager_, glm::vec3(0, 0, 0), 1.0f);
  });
}

void CompositeShapesPanel::onCreateCar() {
  if (ignoreFirstClickCar_) {
    ignoreFirstClickCar_ = false;
    return;
  }

  createAndGroup("Voiture", [this]() {
    return scene::CompositeShapeFactory::createCar(sceneManager_, glm::vec3(0, 0, 0), 1.0f);
  });
}

void CompositeShapesPanel::onCreateFlower() {
  if (ignoreFirstClickFlower_) {
    ignoreFirstClickFlower_ = false;
    return;
  }

  createAndGroup("Fleur", [this]() {
    return scene::CompositeShapeFactory::createFlower(sceneManager_, glm::vec3(0, 0, 0), 1.0f);
  });
}

void CompositeShapesPanel::createAndGroup(const std::string& name,
                                          std::function<std::vector<scene::SceneObject*>()> createFunc) {
  // 1. Créer la forme composée
  std::vector<scene::SceneObject*> objects = createFunc();

  // 2. Sélectionner les objets créés
  selectionManager_.clearSelection();
  for (auto* obj : objects) {
    selectionManager_.select(obj, true); // addToSelection = true
  }

  // 3. Grouper si l'option est activée
  if (autoGroupParam_ && objects.size() > 1) {
    auto groupCmd =
        std::make_unique<editor::GroupCommand>(groupManager_, sceneManager_, selectionManager_, objects);
    history_.execute(std::move(groupCmd));

    ofLogNotice("CompositeShapesPanel")
        << "✅ " << name << " créée et groupée (" << objects.size() << " primitives)";
  } else {
    ofLogNotice("CompositeShapesPanel") << "✅ " << name << " créée (" << objects.size() << " primitives)";
  }
}

} // namespace ui
