/**
 * @file DemoScene.h
 * @brief Demo scene setup with textured objects (extracted from Application)
 * @date 2025-01-18
 */

#pragma once

#include "render/ResourceCache.h"
#include "scene/SceneFactory.h"
#include "scene/SceneManager.h"

namespace scene {

/**
 * @class DemoScene
 * @brief Factory for creating demo scene with sample objects
 *
 * @details Creates:
 * - Demo scene via SceneFactory (primitives 2D/3D)
 * - Procedural Perlin Noise texture
 * - Textured rectangles
 */
class DemoScene {
public:
  /**
   * @brief Create and populate demo scene
   * @param sceneManager Scene manager to add objects to
   * @param sceneFactory Factory for creating demo objects
   * @param resourceCache Resource cache for textures
   *
   * @post Scene contains demo objects (cubes, spheres, rectangles, etc.)
   * @post ResourceCache contains procedural Perlin noise texture
   */
  static void create(scene::SceneManager& sceneManager,
                     scene::SceneFactory& sceneFactory,
                     render::ResourceCache& resourceCache);
};

} // namespace scene
