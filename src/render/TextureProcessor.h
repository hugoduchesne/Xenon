#pragma once

#include "render/Texture.h"
#include <memory>
#include <vector>

namespace render {

enum class ImageFilterType { Grayscale, Sepia, Invert };

class TextureProcessor {
public:
  // Apply simple filters to an ofPixels and return a new ofPixels
  static ofPixels applyFilter(const ofPixels& src, ImageFilterType type);

  // Tone mapping (ACES-like approximation)
  static ofPixels toneMapReinhard(const ofPixels& src, float exposure = 1.0f);

  // Procedural texture generator (checkerboard)
  static std::shared_ptr<Texture> generateCheckerboard(int width, int height, int checks, const std::string& name);
  
  /// \brief Generate a procedural Perlin Noise texture (grayscale)
  /// \param width Texture width in pixels
  /// \param height Texture height in pixels
  /// \param scale Noise frequency (higher = more detail)
  /// \param octaves Number of noise layers (more = more detail)
  /// \param persistence Amplitude decay per octave (0.5 = half amplitude each layer)
  /// \param name Texture name
  /// \return Shared pointer to generated texture
  static std::shared_ptr<Texture> generatePerlinNoise(
      int width, 
      int height, 
      float scale = 10.0f, 
      int octaves = 4,
      float persistence = 0.5f,
      const std::string& name = "PerlinNoise");

private:
  // Helper: Simple Perlin noise implementation (2D)
  static float perlin2D(float x, float y);
  static float fade(float t);
  static float lerp(float t, float a, float b);
  static float grad(int hash, float x, float y);
};

} // namespace render
