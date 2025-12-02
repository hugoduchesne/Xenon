/**
 * @file CompositeShapeFactory.cpp
 * @brief Implémentation de CompositeShapeFactory.
 */

#include "CompositeShapeFactory.h"

#include "ofLog.h"
#include "ofConstants.h"
#include "primitives/2d/Ellipse2D.h"
#include "primitives/2d/Rectangle2D.h"
#include "primitives/2d/Triangle2D.h"

namespace scene {

// Compteurs statiques
int CompositeShapeFactory::houseCounter_ = 0;
int CompositeShapeFactory::treeCounter_ = 0;
int CompositeShapeFactory::stickmanCounter_ = 0;
int CompositeShapeFactory::carCounter_ = 0;
int CompositeShapeFactory::flowerCounter_ = 0;

std::string CompositeShapeFactory::generateName(const std::string& baseName) {
  static int counter = 0;
  return baseName + " " + std::to_string(++counter);
}

std::vector<SceneObject*>
CompositeShapeFactory::createHouse(SceneManager& sceneManager, const glm::vec3& position, float scale) {
  std::vector<SceneObject*> objects;

  // 1. Base (rectangle marron)
  auto base = std::make_unique<Rectangle2D>(100.0f * scale, 80.0f * scale, generateName("Maison Base"));
  base->setPosition(position);
  base->setColor(ofColor(139, 90, 60)); // Marron
  objects.push_back(base.get());
  sceneManager.addObject(std::move(base));

  // 2. Toit (triangle rouge)
  auto roof = std::make_unique<Triangle2D>(120.0f * scale, generateName("Maison Toit"));
  roof->setPosition(position + glm::vec3(0, -60.0f * scale, 0));
  roof->setColor(ofColor(200, 50, 50)); // Rouge
  objects.push_back(roof.get());
  sceneManager.addObject(std::move(roof));

  // 3. Porte (rectangle brun foncé)
  auto door = std::make_unique<Rectangle2D>(25.0f * scale, 40.0f * scale, generateName("Maison Porte"));
  door->setPosition(position + glm::vec3(0, 20.0f * scale, 0));
  door->setColor(ofColor(80, 50, 30)); // Brun foncé
  objects.push_back(door.get());
  sceneManager.addObject(std::move(door));

  // 4. Fenêtre gauche (rectangle bleu clair)
  auto windowL =
      std::make_unique<Rectangle2D>(20.0f * scale, 20.0f * scale, generateName("Maison Fenêtre G"));
  windowL->setPosition(position + glm::vec3(-30.0f * scale, -10.0f * scale, 0));
  windowL->setColor(ofColor(135, 206, 235)); // Bleu ciel
  objects.push_back(windowL.get());
  sceneManager.addObject(std::move(windowL));

  // 5. Fenêtre droite
  auto windowR =
      std::make_unique<Rectangle2D>(20.0f * scale, 20.0f * scale, generateName("Maison Fenêtre D"));
  windowR->setPosition(position + glm::vec3(30.0f * scale, -10.0f * scale, 0));
  windowR->setColor(ofColor(135, 206, 235));
  objects.push_back(windowR.get());
  sceneManager.addObject(std::move(windowR));

  ofLogNotice("CompositeShapeFactory") << "🏠 Maison créée: " << objects.size() << " primitives";
  return objects;
}

std::vector<SceneObject*>
CompositeShapeFactory::createTree(SceneManager& sceneManager, const glm::vec3& position, float scale) {
  std::vector<SceneObject*> objects;

  // 1. Tronc (rectangle marron)
  auto trunk = std::make_unique<Rectangle2D>(20.0f * scale, 80.0f * scale, generateName("Arbre Tronc"));
  trunk->setPosition(position + glm::vec3(0, 40.0f * scale, 0));
  trunk->setColor(ofColor(101, 67, 33)); // Marron
  objects.push_back(trunk.get());
  sceneManager.addObject(std::move(trunk));

  // 2. Feuillage (ellipse verte)
  auto foliage = std::make_unique<Ellipse2D>(80.0f * scale, 80.0f * scale, generateName("Arbre Feuillage"));
  foliage->setPosition(position + glm::vec3(0, -20.0f * scale, 0));
  foliage->setColor(ofColor(34, 139, 34)); // Vert forêt
  objects.push_back(foliage.get());
  sceneManager.addObject(std::move(foliage));

  ofLogNotice("CompositeShapeFactory") << "🌲 Arbre créé: " << objects.size() << " primitives";
  return objects;
}

std::vector<SceneObject*>
CompositeShapeFactory::createStickman(SceneManager& sceneManager, const glm::vec3& position, float scale) {
  std::vector<SceneObject*> objects;

  // 1. Tête (ellipse)
  auto head = std::make_unique<Ellipse2D>(40.0f * scale, 40.0f * scale, generateName("Bonhomme Tête"));
  head->setPosition(position + glm::vec3(0, -50.0f * scale, 0));
  head->setColor(ofColor(255, 220, 177)); // Couleur peau
  objects.push_back(head.get());
  sceneManager.addObject(std::move(head));

  // 2. Corps (rectangle)
  auto body = std::make_unique<Rectangle2D>(30.0f * scale, 60.0f * scale, generateName("Bonhomme Corps"));
  body->setPosition(position + glm::vec3(0, 0, 0));
  body->setColor(ofColor(70, 130, 180)); // Bleu acier
  objects.push_back(body.get());
  sceneManager.addObject(std::move(body));

  // 3. Bras gauche
  auto armL = std::make_unique<Rectangle2D>(8.0f * scale, 50.0f * scale, generateName("Bonhomme Bras G"));
  armL->setPosition(position + glm::vec3(-25.0f * scale, -10.0f * scale, 0));
  armL->setColor(ofColor(255, 220, 177));
  objects.push_back(armL.get());
  sceneManager.addObject(std::move(armL));

  // 4. Bras droit
  auto armR = std::make_unique<Rectangle2D>(8.0f * scale, 50.0f * scale, generateName("Bonhomme Bras D"));
  armR->setPosition(position + glm::vec3(25.0f * scale, -10.0f * scale, 0));
  armR->setColor(ofColor(255, 220, 177));
  objects.push_back(armR.get());
  sceneManager.addObject(std::move(armR));

  // 5. Jambe gauche
  auto legL = std::make_unique<Rectangle2D>(12.0f * scale, 60.0f * scale, generateName("Bonhomme Jambe G"));
  legL->setPosition(position + glm::vec3(-10.0f * scale, 55.0f * scale, 0));
  legL->setColor(ofColor(50, 50, 50)); // Gris foncé
  objects.push_back(legL.get());
  sceneManager.addObject(std::move(legL));

  // 6. Jambe droite
  auto legR = std::make_unique<Rectangle2D>(12.0f * scale, 60.0f * scale, generateName("Bonhomme Jambe D"));
  legR->setPosition(position + glm::vec3(10.0f * scale, 55.0f * scale, 0));
  legR->setColor(ofColor(50, 50, 50));
  objects.push_back(legR.get());
  sceneManager.addObject(std::move(legR));

  ofLogNotice("CompositeShapeFactory") << "😊 Bonhomme créé: " << objects.size() << " primitives";
  return objects;
}

std::vector<SceneObject*>
CompositeShapeFactory::createCar(SceneManager& sceneManager, const glm::vec3& position, float scale) {
  std::vector<SceneObject*> objects;

  // 1. Carrosserie (rectangle rouge)
  auto body =
      std::make_unique<Rectangle2D>(120.0f * scale, 40.0f * scale, generateName("Voiture Carrosserie"));
  body->setPosition(position);
  body->setColor(ofColor(220, 20, 60)); // Rouge cramoisie
  objects.push_back(body.get());
  sceneManager.addObject(std::move(body));

  // 2. Cabine (rectangle bleu)
  auto cabin = std::make_unique<Rectangle2D>(60.0f * scale, 30.0f * scale, generateName("Voiture Cabine"));
  cabin->setPosition(position + glm::vec3(10.0f * scale, -35.0f * scale, 0));
  cabin->setColor(ofColor(135, 206, 235)); // Bleu ciel
  objects.push_back(cabin.get());
  sceneManager.addObject(std::move(cabin));

  // 3. Roue gauche (ellipse noire)
  auto wheelL = std::make_unique<Ellipse2D>(25.0f * scale, 25.0f * scale, generateName("Voiture Roue G"));
  wheelL->setPosition(position + glm::vec3(-35.0f * scale, 25.0f * scale, 0));
  wheelL->setColor(ofColor(30, 30, 30)); // Noir
  objects.push_back(wheelL.get());
  sceneManager.addObject(std::move(wheelL));

  // 4. Roue droite
  auto wheelR = std::make_unique<Ellipse2D>(25.0f * scale, 25.0f * scale, generateName("Voiture Roue D"));
  wheelR->setPosition(position + glm::vec3(35.0f * scale, 25.0f * scale, 0));
  wheelR->setColor(ofColor(30, 30, 30));
  objects.push_back(wheelR.get());
  sceneManager.addObject(std::move(wheelR));

  ofLogNotice("CompositeShapeFactory") << "🚗 Voiture créée: " << objects.size() << " primitives";
  return objects;
}

std::vector<SceneObject*>
CompositeShapeFactory::createFlower(SceneManager& sceneManager, const glm::vec3& position, float scale) {
  std::vector<SceneObject*> objects;

  // 1. Tige (rectangle vert)
  auto stem = std::make_unique<Rectangle2D>(8.0f * scale, 100.0f * scale, generateName("Fleur Tige"));
  stem->setPosition(position + glm::vec3(0, 50.0f * scale, 0));
  stem->setColor(ofColor(34, 139, 34)); // Vert
  objects.push_back(stem.get());
  sceneManager.addObject(std::move(stem));

  // 2-6. Pétales (ellipses roses autour du centre)
  const float petalSize = 30.0f * scale;
  const float distance = 35.0f * scale;
  const ofColor petalColor(255, 105, 180); // Rose vif

  for (int i = 0; i < 5; ++i) {
    float angle = (i * 72.0f) * (PI / 180.0f); // 72° entre chaque pétale
    float x = distance * std::cos(angle);
    float y = -distance * std::sin(angle); // Y inversé (coordonnées écran)

    auto petal = std::make_unique<Ellipse2D>(petalSize, petalSize, generateName("Fleur Pétale"));
    petal->setPosition(position + glm::vec3(x, y, 0));
    petal->setColor(petalColor);
    objects.push_back(petal.get());
    sceneManager.addObject(std::move(petal));
  }

  // 7. Centre (ellipse jaune)
  auto center = std::make_unique<Ellipse2D>(25.0f * scale, 25.0f * scale, generateName("Fleur Centre"));
  center->setPosition(position);
  center->setColor(ofColor(255, 215, 0)); // Jaune doré
  objects.push_back(center.get());
  sceneManager.addObject(std::move(center));

  ofLogNotice("CompositeShapeFactory") << "🌸 Fleur créée: " << objects.size() << " primitives";
  return objects;
}

} // namespace scene
