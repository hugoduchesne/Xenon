/**
 * @file Cubemap.cpp
 * @brief Implementation of Cubemap
 */

#include "Cubemap.h"
#include "ofImage.h"
#include "ofLog.h"
#include <GL/glew.h>

namespace render {

Cubemap::Cubemap() {}

Cubemap::~Cubemap() {
  deleteGLTexture();
}

bool Cubemap::loadFromFiles(const std::string& right,
                             const std::string& left,
                             const std::string& top,
                             const std::string& bottom,
                             const std::string& front,
                             const std::string& back) {
  // Create OpenGL cubemap texture
  createGLTexture();

  // Load each face
  std::array<std::string, 6> paths = {right, left, top, bottom, front, back};

  for (int i = 0; i < 6; ++i) {
    if (!loadFace(paths[i], i)) {
      ofLogError("Cubemap") << "Failed to load face " << i << ": " << paths[i];
      deleteGLTexture();
      return false;
    }
  }

  allocated_ = true;
  ofLogNotice("Cubemap") << "✅ Cubemap loaded successfully (" << faceSize_ << "x" << faceSize_
                         << " per face)";
  return true;
}

bool Cubemap::loadFromEquirectangular(const std::string& path) {
  // TODO: Implement equirectangular to cubemap conversion
  ofLogWarning("Cubemap") << "Equirectangular loading not yet implemented";
  return false;
}

bool Cubemap::loadFromAtlas(const std::string& path, const std::string& layout) {
  // Load the atlas image
  ofImage atlasImg;
  if (!atlasImg.load(path)) {
    ofLogError("Cubemap") << "Cannot load atlas image: " << path;
    return false;
  }

  int atlasWidth = atlasImg.getWidth();
  int atlasHeight = atlasImg.getHeight();
  ofPixels& atlasPixels = atlasImg.getPixels();

  // Create OpenGL cubemap texture
  createGLTexture();

  // Determine face size and extract faces based on layout
  if (layout == "horizontal") {
    // Horizontal cross layout: 4x3 grid
    // Expected format:
    //        [TOP]
    // [LEFT][FRONT][RIGHT][BACK]
    //        [BOTTOM]
    
    if (atlasWidth != atlasHeight * 4 / 3) {
      ofLogError("Cubemap") << "Atlas dimensions invalid for horizontal layout: " << atlasWidth << "x" << atlasHeight;
      ofLogError("Cubemap") << "Expected 4:3 ratio (e.g., 1024x768 for 256x256 faces)";
      return false;
    }

    faceSize_ = atlasWidth / 4;

    // Extract each face from the atlas
    // Order: RIGHT(+X), LEFT(-X), TOP(+Y), BOTTOM(-Y), FRONT(+Z), BACK(-Z)
    
    // Face positions in atlas (x, y in face units)
    // Layout of daylight.png (horizontal cross):
    //        [BOTTOM]   (1,0) ← Swapped
    // [LEFT][FRONT][RIGHT][BACK]  (0,1) (1,1) (2,1) (3,1)
    //        [TOP]      (1,2) ← Swapped
    
    struct FacePos { int x; int y; };
    FacePos facePositions[6] = {
      {2, 1}, // RIGHT (+X)   - index 0
      {0, 1}, // LEFT (-X)    - index 1
      {1, 2}, // TOP (+Y)     - index 2 (swapped with BOTTOM)
      {1, 0}, // BOTTOM (-Y)  - index 3 (swapped with TOP)
      {1, 1}, // FRONT (+Z)   - index 4
      {3, 1}  // BACK (-Z)    - index 5
    };

    for (int i = 0; i < 6; ++i) {
      // Crop the face from atlas
      ofPixels facePixels;
      atlasPixels.cropTo(facePixels, 
                        facePositions[i].x * faceSize_, 
                        facePositions[i].y * faceSize_, 
                        faceSize_, 
                        faceSize_);

      // ✅ Try flipping all faces vertically (OpenGL expects Y-up)
      facePixels.mirror(true, false);

      // Upload to OpenGL
      GLenum format = (facePixels.getNumChannels() == 4) ? GL_RGBA : GL_RGB;
      GLenum target = GL_TEXTURE_CUBE_MAP_POSITIVE_X + i;
      
      glBindTexture(GL_TEXTURE_CUBE_MAP, textureID_);
      glTexImage2D(target, 0, GL_RGB, faceSize_, faceSize_, 0, format, GL_UNSIGNED_BYTE, facePixels.getData());
      
      ofLogVerbose("Cubemap") << "Face " << i << " extracted and flipped from atlas at (" 
                              << facePositions[i].x << ", " << facePositions[i].y << ")";
    }

    allocated_ = true;
    ofLogNotice("Cubemap") << "✅ Cubemap loaded from atlas (" << faceSize_ << "x" << faceSize_ << " per face)";
    return true;
  }
  else if (layout == "vertical") {
    // Vertical cross layout: 3x4 grid
    // Similar implementation for vertical layout
    ofLogWarning("Cubemap") << "Vertical layout not yet implemented";
    return false;
  }
  else {
    ofLogError("Cubemap") << "Unknown atlas layout: " << layout;
    return false;
  }
}

void Cubemap::bind() const {
  if (allocated_) {
    glBindTexture(GL_TEXTURE_CUBE_MAP, textureID_);
  }
}

void Cubemap::unbind() const {
  glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
}

bool Cubemap::isAllocated() const {
  return allocated_;
}

// === Private methods ===

bool Cubemap::loadFace(const std::string& path, int faceIndex) {
  // Load image with ofImage
  ofImage img;
  if (!img.load(path)) {
    ofLogError("Cubemap") << "Cannot load image: " << path;
    return false;
  }

  // Check if all faces have the same size
  int width = img.getWidth();
  int height = img.getHeight();

  if (width != height) {
    ofLogError("Cubemap") << "Face " << faceIndex << " is not square: " << width << "x" << height;
    return false;
  }

  if (faceIndex == 0) {
    faceSize_ = width;
  } else if (width != faceSize_) {
    ofLogError("Cubemap") << "Face " << faceIndex << " size mismatch: expected " << faceSize_
                          << ", got " << width;
    return false;
  }

  // Get pixel data
  ofPixels& pixels = img.getPixels();

  // Determine format
  GLenum format = GL_RGB;
  if (pixels.getNumChannels() == 4) {
    format = GL_RGBA;
  } else if (pixels.getNumChannels() == 1) {
    format = GL_RED;
  }

  // Upload to OpenGL
  GLenum target = GL_TEXTURE_CUBE_MAP_POSITIVE_X + faceIndex;
  glBindTexture(GL_TEXTURE_CUBE_MAP, textureID_);
  glTexImage2D(target, 0, GL_RGB, width, height, 0, format, GL_UNSIGNED_BYTE, pixels.getData());

  ofLogVerbose("Cubemap") << "Face " << faceIndex << " loaded: " << path;
  return true;
}

void Cubemap::createGLTexture() {
  if (textureID_ != 0) {
    deleteGLTexture();
  }

  glGenTextures(1, &textureID_);
  glBindTexture(GL_TEXTURE_CUBE_MAP, textureID_);

  // Set texture parameters
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

  glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
}

void Cubemap::deleteGLTexture() {
  if (textureID_ != 0) {
    glDeleteTextures(1, &textureID_);
    textureID_ = 0;
    allocated_ = false;
  }
}

} // namespace render
