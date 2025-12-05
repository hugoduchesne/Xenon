#include "TextureProcessor.h"
#include "ofImage.h"
#include "ofLog.h"
#include "ResourceCache.h"
#include <glm/glm.hpp>

namespace render {

ofPixels TextureProcessor::applyFilter(const ofPixels& src, ImageFilterType type) {
  ofPixels out = src;
  int channels = src.getNumChannels();
  if (channels < 3) return out;

  for (int y = 0; y < src.getHeight(); ++y) {
    for (int x = 0; x < src.getWidth(); ++x) {
      ofColor c = src.getColor(x, y);
      ofColor r = c;
      switch (type) {
      case ImageFilterType::Grayscale: {
        int l = static_cast<int>(0.299f * c.r + 0.587f * c.g + 0.114f * c.b);
        r = ofColor(l, l, l, c.a);
        break;
      }
      case ImageFilterType::Sepia: {
        int tr = static_cast<int>(0.393f * c.r + 0.769f * c.g + 0.189f * c.b);
        int tg = static_cast<int>(0.349f * c.r + 0.686f * c.g + 0.168f * c.b);
        int tb = static_cast<int>(0.272f * c.r + 0.534f * c.g + 0.131f * c.b);
        r = ofColor(std::min(255, tr), std::min(255, tg), std::min(255, tb), c.a);
        break;
      }
      case ImageFilterType::Invert: {
        r = ofColor(255 - c.r, 255 - c.g, 255 - c.b, c.a);
        break;
      }
      }
      out.setColor(x, y, r);
    }
  }

  return out;
}

ofPixels TextureProcessor::toneMapReinhard(const ofPixels& src, float exposure) {
  ofPixels out = src;
  int w = src.getWidth();
  int h = src.getHeight();
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      ofColor c = src.getColor(x, y);
      // Convert to [0,1]
      float r = (c.r / 255.0f) * exposure;
      float g = (c.g / 255.0f) * exposure;
      float b = (c.b / 255.0f) * exposure;

      // Reinhard tone mapping
      r = r / (1.0f + r);
      g = g / (1.0f + g);
      b = b / (1.0f + b);

      ofColor rc(static_cast<int>(glm::clamp(r * 255.0f, 0.0f, 255.0f)),
                 static_cast<int>(glm::clamp(g * 255.0f, 0.0f, 255.0f)),
                 static_cast<int>(glm::clamp(b * 255.0f, 0.0f, 255.0f)), c.a);
      out.setColor(x, y, rc);
    }
  }
  return out;
}

std::shared_ptr<Texture> TextureProcessor::generateCheckerboard(int width, int height, int checks, const std::string& name) {
  ofPixels p;
  p.allocate(width, height, OF_PIXELS_RGB);
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      int cx = (x * checks) / width;
      int cy = (y * checks) / height;
      bool black = ((cx + cy) % 2) == 0;
      ofColor c = black ? ofColor::black : ofColor::white;
      p.setColor(x, y, c);
    }
  }

  auto tex = std::make_shared<Texture>();
  ofTexture& t = tex->getMutableOFTexture();
  t.allocate(p);
  tex->setName(name);
  return tex;
}

std::shared_ptr<Texture> TextureProcessor::generatePerlinNoise(
    int width, 
    int height, 
    float scale, 
    int octaves,
    float persistence,
    const std::string& name) {
  
  ofPixels p;
  p.allocate(width, height, OF_PIXELS_RGB);

  // Generate multi-octave Perlin noise
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      float amplitude = 1.0f;
      float frequency = 1.0f;
      float noiseValue = 0.0f;
      float maxValue = 0.0f;

      // Sum multiple octaves
      for (int i = 0; i < octaves; ++i) {
        float sampleX = (x / static_cast<float>(width)) * scale * frequency;
        float sampleY = (y / static_cast<float>(height)) * scale * frequency;
        
        float perlinVal = perlin2D(sampleX, sampleY);
        noiseValue += perlinVal * amplitude;
        maxValue += amplitude;

        amplitude *= persistence;
        frequency *= 2.0f;
      }

      // Normalize to [0, 1]
      noiseValue /= maxValue;
      noiseValue = (noiseValue + 1.0f) * 0.5f; // Map [-1,1] to [0,1]

      int gray = static_cast<int>(glm::clamp(noiseValue * 255.0f, 0.0f, 255.0f));
      p.setColor(x, y, ofColor(gray, gray, gray));
    }
  }

  auto tex = std::make_shared<Texture>();
  ofTexture& t = tex->getMutableOFTexture();
  t.allocate(p);
  tex->setName(name);
  return tex;
}

// Perlin noise helper functions (Ken Perlin's improved noise)
float TextureProcessor::fade(float t) {
  return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
}

float TextureProcessor::lerp(float t, float a, float b) {
  return a + t * (b - a);
}

float TextureProcessor::grad(int hash, float x, float y) {
  int h = hash & 15;
  float u = h < 8 ? x : y;
  float v = h < 4 ? y : (h == 12 || h == 14 ? x : 0);
  return ((h & 1) == 0 ? u : -u) + ((h & 2) == 0 ? v : -v);
}

float TextureProcessor::perlin2D(float x, float y) {
  // Permutation table (Ken Perlin's original)
  static const int p[512] = {
      151, 160, 137, 91, 90, 15, 131, 13, 201, 95, 96, 53, 194, 233, 7, 225, 140, 36, 103, 30, 69, 142,
      8, 99, 37, 240, 21, 10, 23, 190, 6, 148, 247, 120, 234, 75, 0, 26, 197, 62, 94, 252, 219, 203, 117,
      35, 11, 32, 57, 177, 33, 88, 237, 149, 56, 87, 174, 20, 125, 136, 171, 168, 68, 175, 74, 165, 71,
      134, 139, 48, 27, 166, 77, 146, 158, 231, 83, 111, 229, 122, 60, 211, 133, 230, 220, 105, 92, 41,
      55, 46, 245, 40, 244, 102, 143, 54, 65, 25, 63, 161, 1, 216, 80, 73, 209, 76, 132, 187, 208, 89,
      18, 169, 200, 196, 135, 130, 116, 188, 159, 86, 164, 100, 109, 198, 173, 186, 3, 64, 52, 217, 226,
      250, 124, 123, 5, 202, 38, 147, 118, 126, 255, 82, 85, 212, 207, 206, 59, 227, 47, 16, 58, 17, 182,
      189, 28, 42, 223, 183, 170, 213, 119, 248, 152, 2, 44, 154, 163, 70, 221, 153, 101, 155, 167, 43,
      172, 9, 129, 22, 39, 253, 19, 98, 108, 110, 79, 113, 224, 232, 178, 185, 112, 104, 218, 246, 97,
      228, 251, 34, 242, 193, 238, 210, 144, 12, 191, 179, 162, 241, 81, 51, 145, 235, 249, 14, 239,
      107, 49, 192, 214, 31, 181, 199, 106, 157, 184, 84, 204, 176, 115, 121, 50, 45, 127, 4, 150, 254,
      138, 236, 205, 93, 222, 114, 67, 29, 24, 72, 243, 141, 128, 195, 78, 66, 215, 61, 156, 180,
      // Repeat for wrapping
      151, 160, 137, 91, 90, 15, 131, 13, 201, 95, 96, 53, 194, 233, 7, 225, 140, 36, 103, 30, 69, 142,
      8, 99, 37, 240, 21, 10, 23, 190, 6, 148, 247, 120, 234, 75, 0, 26, 197, 62, 94, 252, 219, 203, 117,
      35, 11, 32, 57, 177, 33, 88, 237, 149, 56, 87, 174, 20, 125, 136, 171, 168, 68, 175, 74, 165, 71,
      134, 139, 48, 27, 166, 77, 146, 158, 231, 83, 111, 229, 122, 60, 211, 133, 230, 220, 105, 92, 41,
      55, 46, 245, 40, 244, 102, 143, 54, 65, 25, 63, 161, 1, 216, 80, 73, 209, 76, 132, 187, 208, 89,
      18, 169, 200, 196, 135, 130, 116, 188, 159, 86, 164, 100, 109, 198, 173, 186, 3, 64, 52, 217, 226,
      250, 124, 123, 5, 202, 38, 147, 118, 126, 255, 82, 85, 212, 207, 206, 59, 227, 47, 16, 58, 17, 182,
      189, 28, 42, 223, 183, 170, 213, 119, 248, 152, 2, 44, 154, 163, 70, 221, 153, 101, 155, 167, 43,
      172, 9, 129, 22, 39, 253, 19, 98, 108, 110, 79, 113, 224, 232, 178, 185, 112, 104, 218, 246, 97,
      228, 251, 34, 242, 193, 238, 210, 144, 12, 191, 179, 162, 241, 81, 51, 145, 235, 249, 14, 239,
      107, 49, 192, 214, 31, 181, 199, 106, 157, 184, 84, 204, 176, 115, 121, 50, 45, 127, 4, 150, 254,
      138, 236, 205, 93, 222, 114, 67, 29, 24, 72, 243, 141, 128, 195, 78, 66, 215, 61, 156, 180};

  // Find unit grid cell containing point
  int X = static_cast<int>(std::floor(x)) & 255;
  int Y = static_cast<int>(std::floor(y)) & 255;

  // Relative x,y within cell
  x -= std::floor(x);
  y -= std::floor(y);

  // Compute fade curves
  float u = fade(x);
  float v = fade(y);

  // Hash coordinates of 4 corners
  int aa = p[p[X] + Y];
  int ab = p[p[X] + Y + 1];
  int ba = p[p[X + 1] + Y];
  int bb = p[p[X + 1] + Y + 1];

  // Blend results from 4 corners
  float res = lerp(v, lerp(u, grad(aa, x, y), grad(ba, x - 1, y)),
                   lerp(u, grad(ab, x, y - 1), grad(bb, x - 1, y - 1)));

  return res;
}

} // namespace render
