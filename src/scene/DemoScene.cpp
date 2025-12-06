/**
 * @file DemoScene.cpp
 * @brief Implementation of demo scene setup
 */

#include "DemoScene.h"

#include "Object2D.h"
#include "primitives/PrimitiveFactory.h"
#include "render/TextureProcessor.h"

namespace scene {

void DemoScene::create(scene::SceneManager& sceneManager,
                       scene::SceneFactory& sceneFactory,
                       render::ResourceCache& resourceCache) {
  // 1. Create demo scene with primitives
  sceneFactory.createDemoScene();

  // 2. Generate procedural Perlin Noise texture
  auto perlinNoise = render::TextureProcessor::generatePerlinNoise(
      512, 512,  // Size: 512x512
      8.0f,      // Scale: frequency of the noise
      6,         // Octaves: number of layers
      0.5f,      // Persistence: amplitude decay
      "ProceduralPerlinNoise");
  resourceCache.addTexture("procedural:perlin", perlinNoise);

  // 3. Create two textured rectangles
  auto spherePlane = primitives::PrimitiveFactory::createRectangle(140, 140, "SpherePlane");
  spherePlane->setPosition(glm::vec2(-150, 0));
  spherePlane->setTexture(perlinNoise);
  sceneManager.addObject(std::move(spherePlane));

  auto cubePlane = primitives::PrimitiveFactory::createRectangle(140, 140, "CubePlane");
  cubePlane->setPosition(glm::vec2(150, 0));
  cubePlane->setTexture(perlinNoise);
  sceneManager.addObject(std::move(cubePlane));

  ofLogNotice("DemoScene") << "✅ Demo scene created (procedural Perlin noise texture)";
}

} // namespace scene
