#include "SceneFactory.h"

#include "SceneManager.h"
#include "SelectionManager.h"
#include "primitives/PrimitiveFactory.h"

namespace scene {

SceneFactory::SceneFactory(SceneManager& sceneManager, SelectionManager& selectionManager)
    : sceneManager_(sceneManager), selectionManager_(selectionManager) {}

SceneObject* SceneFactory::createObject(const std::string& objectType, glm::vec2 centerPos) {
  // Objets 2D
  if (objectType == "Rectangle2D") {
    auto rect = primitives::PrimitiveFactory::createRectangle(100, 60, "Rectangle");
    rect->setPosition(centerPos);
    auto* rectPtr = sceneManager_.addObject(std::move(rect));
    selectionManager_.select(rectPtr);
    return rectPtr;
  } else if (objectType == "Ellipse2D") {
    auto ellipse = primitives::PrimitiveFactory::createEllipse(50, 30, "Ellipse");
    ellipse->setPosition(centerPos);
    auto* ellipsePtr = sceneManager_.addObject(std::move(ellipse));
    selectionManager_.select(ellipsePtr);
    return ellipsePtr;
  } else if (objectType == "Polygon2D") {
    auto polygon = primitives::PrimitiveFactory::createPolygon(6, 50, "Polygon");
    polygon->setPosition(centerPos);
    auto* polygonPtr = sceneManager_.addObject(std::move(polygon));
    selectionManager_.select(polygonPtr);
    return polygonPtr;
  } else if (objectType == "Star2D") {
    auto star = primitives::PrimitiveFactory::createStar(5, 60, 25, "Star");
    star->setPosition(centerPos);
    auto* starPtr = sceneManager_.addObject(std::move(star));
    selectionManager_.select(starPtr);
    return starPtr;
  } else if (objectType == "Line2D") {
    auto line = primitives::PrimitiveFactory::createLine(150, "Line");
    line->setPosition(centerPos);
    auto* linePtr = sceneManager_.addObject(std::move(line));
    selectionManager_.select(linePtr);
    return linePtr;
  } else if (objectType == "Triangle2D") {
    auto triangle = primitives::PrimitiveFactory::createTriangle(80, "Triangle");
    triangle->setPosition(centerPos);
    auto* trianglePtr = sceneManager_.addObject(std::move(triangle));
    selectionManager_.select(trianglePtr);
    return trianglePtr;
  }
  // Objets 3D
  else if (objectType == "Sphere3D") {
    auto sphere = primitives::PrimitiveFactory::createSphere(50.0f, 32, "Sphere");
    sphere->setPosition3D(glm::vec3(centerPos.x, centerPos.y, 0.0f));
    auto* spherePtr = sceneManager_.addObject(std::move(sphere));
    selectionManager_.select(spherePtr);
    return spherePtr;
  } else if (objectType == "Cube3D") {
    auto cube = primitives::PrimitiveFactory::createCube(80.0f, "Cube");
    cube->setPosition3D(glm::vec3(centerPos.x, centerPos.y, 0.0f));
    auto* cubePtr = sceneManager_.addObject(std::move(cube));
    selectionManager_.select(cubePtr);
    return cubePtr;
  }

  return nullptr;
}

void SceneFactory::createDemoScene() {
  // Créer des rectangles
  auto rect1 = primitives::PrimitiveFactory::createRectangle(220, 120, "Rectangle 1");
  rect1->setPosition(glm::vec2(300, 200));
  rect1->setFillColor(ofColor(255, 100, 100, 180));
  rect1->setStrokeColor(ofColor(200, 50, 50));
  rect1->setStrokeWidth(3.0f);
  sceneManager_.addObject(std::move(rect1));

  auto rect2 = primitives::PrimitiveFactory::createRectangle(150, 150, "Rectangle 2");
  rect2->setPosition(glm::vec2(200, 400));
  rect2->setFillColor(ofColor(100, 100, 255, 180));
  rect2->setStrokeColor(ofColor(50, 50, 200));
  rect2->setStrokeWidth(2.5f);
  sceneManager_.addObject(std::move(rect2));

  auto rect3 = primitives::PrimitiveFactory::createRectangle(180, 90, "Rectangle 3");
  rect3->setPosition(glm::vec2(600, 350));
  rect3->setFillColor(ofColor(255, 200, 100, 180));
  rect3->setStrokeColor(ofColor(200, 150, 50));
  rect3->setStrokeWidth(2.0f);
  sceneManager_.addObject(std::move(rect3));

  // Créer des ellipses
  auto ellipse1 = primitives::PrimitiveFactory::createEllipse(80, 50, "Ellipse 1");
  ellipse1->setPosition(glm::vec2(550, 150));
  ellipse1->setFillColor(ofColor(100, 255, 100, 180));
  ellipse1->setStrokeColor(ofColor(50, 200, 50));
  ellipse1->setStrokeWidth(2.0f);
  sceneManager_.addObject(std::move(ellipse1));

  auto ellipse2 = primitives::PrimitiveFactory::createEllipse(60, 60, "Ellipse 2");
  ellipse2->setPosition(glm::vec2(400, 480));
  ellipse2->setFillColor(ofColor(255, 255, 100, 180));
  ellipse2->setStrokeColor(ofColor(200, 200, 50));
  ellipse2->setStrokeWidth(2.0f);
  sceneManager_.addObject(std::move(ellipse2));

  // Créer une étoile
  auto star = primitives::PrimitiveFactory::createStar(5, 70, 30, "Star 1");
  star->setPosition(glm::vec2(700, 250));
  star->setFillColor(ofColor(255, 215, 0, 180));
  star->setStrokeColor(ofColor(200, 165, 0));
  star->setStrokeWidth(2.5f);
  sceneManager_.addObject(std::move(star));

  // Créer une sphère 3D
  auto sphere = primitives::PrimitiveFactory::createSphere(60.0f, 32, "Sphere 1");
  sphere->setPosition3D(glm::vec3(200, 200, 100));
  sphere->setColor(ofColor(150, 150, 255));
  sceneManager_.addObject(std::move(sphere));

  // Créer un cube 3D
  auto cube = primitives::PrimitiveFactory::createCube(100.0f, "Cube 1");
  cube->setPosition3D(glm::vec3(600, 400, 150));
  cube->setColor(ofColor(255, 150, 150));
  sceneManager_.addObject(std::move(cube));
}

} // namespace scene
