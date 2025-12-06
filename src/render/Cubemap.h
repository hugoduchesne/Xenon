/**
 * @file Cubemap.h
 * @brief Cubemap texture manager for skybox and environment mapping
 * @date 2025-01-18
 */

#pragma once

#include "ofTexture.h"
#include <glm/glm.hpp>
#include <array>
#include <string>

namespace render {

/**
 * @class Cubemap
 * @brief Manages a cubemap texture (6 faces) for skybox and reflections
 *
 * @details A cubemap is a texture with 6 faces representing a cube environment:
 * - Right  (+X)
 * - Left   (-X)
 * - Top    (+Y)
 * - Bottom (-Y)
 * - Front  (+Z)
 * - Back   (-Z)
 *
 * Usage:
 * ```cpp
 * Cubemap skybox;
 * skybox.loadFromFiles("skybox_right.jpg", "skybox_left.jpg", ...);
 * skybox.bind();
 * // Draw skybox or reflective objects
 * skybox.unbind();
 * ```
 *
 * @note Requires OpenGL 3.0+ for GL_TEXTURE_CUBE_MAP
 */
class Cubemap {
public:
  /**
   * @brief Face enumeration for cubemap
   */
  enum class Face {
    RIGHT = 0,  // +X
    LEFT = 1,   // -X
    TOP = 2,    // +Y
    BOTTOM = 3, // -Y
    FRONT = 4,  // +Z
    BACK = 5    // -Z
  };

  /**
   * @brief Default constructor
   */
  Cubemap();

  /**
   * @brief Destructor
   */
  ~Cubemap();

  /**
   * @brief Load cubemap from 6 individual image files
   * @param right Path to right face (+X)
   * @param left Path to left face (-X)
   * @param top Path to top face (+Y)
   * @param bottom Path to bottom face (-Y)
   * @param front Path to front face (+Z)
   * @param back Path to back face (-Z)
   * @return true if all faces loaded successfully
   *
   * @details All images must have the same dimensions (usually 512x512 or 1024x1024)
   */
  bool loadFromFiles(const std::string& right,
                     const std::string& left,
                     const std::string& top,
                     const std::string& bottom,
                     const std::string& front,
                     const std::string& back);

  /**
   * @brief Load cubemap from a single equirectangular image
   * @param path Path to equirectangular HDR/PNG image
   * @return true if conversion successful
   *
   * @note This converts a 2:1 panorama image into a cubemap
   * @note Requires shader for conversion (to be implemented)
   */
  bool loadFromEquirectangular(const std::string& path);

  /**
   * @brief Load cubemap from a single atlas image (horizontal or vertical cross)
   * @param path Path to cubemap atlas image
   * @param layout Atlas layout ("horizontal" or "vertical")
   * @return true if loading successful
   *
   * @details Supported layouts:
   * - "horizontal": [LEFT][FRONT][RIGHT][BACK] + [TOP] + [BOTTOM]
   * - "vertical": Cross layout with TOP/BOTTOM/FRONT/BACK/LEFT/RIGHT
   */
  bool loadFromAtlas(const std::string& path, const std::string& layout = "horizontal");

  /**
   * @brief Bind cubemap to GL_TEXTURE_CUBE_MAP
   * @post Cubemap is active for rendering
   */
  void bind() const;

  /**
   * @brief Unbind cubemap
   */
  void unbind() const;

  /**
   * @brief Check if cubemap is loaded
   * @return true if all 6 faces are allocated
   */
  bool isAllocated() const;

  /**
   * @brief Get OpenGL texture ID
   * @return Texture ID (for shader binding)
   */
  GLuint getTextureID() const {
    return textureID_;
  }

  /**
   * @brief Get face size (width/height)
   * @return Size in pixels
   */
  int getFaceSize() const {
    return faceSize_;
  }

private:
  GLuint textureID_ = 0;  ///< OpenGL cubemap texture ID
  int faceSize_ = 0;      ///< Size of each face (square)
  bool allocated_ = false; ///< Allocation status

  /**
   * @brief Helper to load a single face from file
   * @param path Path to image file
   * @param face Face index (0-5)
   * @return true if loaded successfully
   */
  bool loadFace(const std::string& path, int faceIndex);

  /**
   * @brief Create OpenGL cubemap texture
   */
  void createGLTexture();

  /**
   * @brief Delete OpenGL cubemap texture
   */
  void deleteGLTexture();
};

} // namespace render
