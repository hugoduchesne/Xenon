/**
 * @file SkyboxRenderer.h
 * @brief Renders a skybox using a cubemap
 * @date 2025-01-18
 */

#pragma once

#include "Cubemap.h"
#include "ofShader.h"
#include "ofVbo.h"
#include <glm/glm.hpp>
#include <memory>

namespace render {

/**
 * @class SkyboxRenderer
 * @brief Renders an environment skybox using cubemap
 *
 * @details A skybox is a large cube rendered around the camera that creates
 * the illusion of a distant environment. It uses a cubemap texture.
 *
 * Rendering technique:
 * - Disable depth writing (draw behind everything)
 * - Use camera direction as UV lookup (no translation)
 * - Render a cube mesh with inverted normals
 *
 * Usage:
 * ```cpp
 * SkyboxRenderer skybox;
 * skybox.setup(cubemap);
 *
 * // In render loop:
 * skybox.draw(camera);
 * ```
 */
class SkyboxRenderer {
public:
  /**
   * @brief Setup skybox with a cubemap
   * @param cubemap Shared pointer to cubemap
   * @return true if setup successful
   */
  bool setup(std::shared_ptr<Cubemap> cubemap);

  /**
   * @brief Draw skybox
   * @param viewMatrix Camera view matrix (without translation)
   * @param projectionMatrix Camera projection matrix
   *
   * @details Draws the skybox as a background (depth test disabled)
   */
  void draw(const glm::mat4& viewMatrix, const glm::mat4& projectionMatrix);

  /**
   * @brief Check if skybox is ready
   * @return true if cubemap is loaded
   */
  bool isReady() const {
    return cubemap_ && cubemap_->isAllocated();
  }

  /**
   * @brief Set skybox brightness
   * @param brightness Brightness multiplier (default: 1.0)
   */
  void setBrightness(float brightness) {
    brightness_ = brightness;
  }

private:
  std::shared_ptr<Cubemap> cubemap_;
  ofShader shader_;
  ofVbo skyboxVbo_;
  float brightness_ = 1.0f;

  /**
   * @brief Create skybox cube mesh (vertices only, no UVs needed)
   */
  void createSkyboxMesh();

  /**
   * @brief Load skybox shader
   * @return true if shader loaded successfully
   */
  bool loadShader();
};

} // namespace render
