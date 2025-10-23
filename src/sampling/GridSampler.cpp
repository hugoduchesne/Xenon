/**
 * @file GridSampler.cpp
 * @brief Implémentation de GridSampler.
 */

#include "GridSampler.h"

#include "ofLog.h"


namespace sampling {

std::vector<GridSample> GridSampler::sample(const ofPixels& source, const GridSettings& settings) {
  std::vector<GridSample> samples;

  if (!source.isAllocated() || settings.rows <= 0 || settings.cols <= 0) {
    ofLogError("GridSampler") << "❌ Source invalide ou grille invalide (rows: " << settings.rows
                              << ", cols: " << settings.cols << ")";
    return samples;
  }

  int sourceWidth = source.getWidth();
  int sourceHeight = source.getHeight();

  // Calculer taille tuile
  auto [tileWidth, tileHeight] = calculateTileSize(sourceWidth, sourceHeight, settings);

  ofLogNotice("GridSampler") << "📐 Échantillonnage grille " << settings.rows << "x" << settings.cols << " ("
                             << sourceWidth << "x" << sourceHeight << " → tuiles " << tileWidth << "x"
                             << tileHeight << ")";

  // Découper en tuiles
  samples.reserve(settings.rows * settings.cols);

  for (int row = 0; row < settings.rows; ++row) {
    for (int col = 0; col < settings.cols; ++col) {
      GridSample sample;
      sample.row = row;
      sample.col = col;

      // Calculer région source
      int x = col * tileWidth;
      int y = row * tileHeight;

      // Clamper pour éviter débordement
      int w = std::min(tileWidth, sourceWidth - x);
      int h = std::min(tileHeight, sourceHeight - y);

      sample.region = ofRectangle(x, y, w, h);

      // Extraire pixels de la tuile
      sample.pixels.allocate(w, h, source.getPixelFormat());
      source.cropTo(sample.pixels, x, y, w, h);

      samples.push_back(std::move(sample));
    }
  }

  ofLogNotice("GridSampler") << "✅ " << samples.size() << " tuiles générées";
  return samples;
}

std::pair<int, int>
GridSampler::calculateTileSize(int sourceWidth, int sourceHeight, const GridSettings& settings) {
  int tileWidth = sourceWidth / settings.cols;
  int tileHeight = sourceHeight / settings.rows;
  return {tileWidth, tileHeight};
}

} // namespace sampling
