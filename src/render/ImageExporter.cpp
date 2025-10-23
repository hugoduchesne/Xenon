/**
 * @file ImageExporter.cpp
 * @brief Implémentation de ImageExporter.
 */

#include "ImageExporter.h"

#include "ofFbo.h"
#include "ofGraphics.h"
#include "ofImage.h"
#include "ofLog.h"

#include <filesystem>

namespace render {

bool ImageExporter::exportFrame(const std::string& path,
                                const ExportSettings& settings,
                                std::function<void()> renderFunc) {
  if (!renderFunc) {
    ofLogError("ImageExporter") << "❌ renderFunc est null";
    return false;
  }

  // 1. Calculer résolution de rendu (avec supersampling)
  auto [renderWidth, renderHeight] = calculateRenderSize(settings);

  ofLogNotice("ImageExporter") << "📸 Export frame: " << settings.width << "x" << settings.height
                               << " (rendu: " << renderWidth << "x" << renderHeight
                               << ", MSAA: " << settings.msaa
                               << "x, supersampling: " << settings.supersampling << "x)";

  // 2. Créer FBO
  ofFbo fbo;
  ofFboSettings fboSettings;
  fboSettings.width = renderWidth;
  fboSettings.height = renderHeight;
  fboSettings.numSamples = settings.msaa;
  fboSettings.useDepth = true;
  fboSettings.internalformat = GL_RGBA; // Support alpha si transparent

  fbo.allocate(fboSettings);

  if (!fbo.isAllocated()) {
    ofLogError("ImageExporter") << "❌ Échec allocation FBO (" << renderWidth << "x" << renderHeight << ")";
    return false;
  }

  // 3. Rendre dans le FBO
  fbo.begin();
  if (settings.transparentBg) {
    ofClear(0, 0, 0, 0); // Transparent
  } else {
    ofClear(50, 255); // Gris foncé (défaut Xenon)
  }

  // Appeler la fonction de rendu
  renderFunc();

  fbo.end();

  // 4. Lire les pixels
  ofPixels pixels;
  fbo.readToPixels(pixels);

  // 5. Downscale si supersampling > 1
  if (settings.supersampling > 1) {
    ofImage tempImg;
    tempImg.setFromPixels(pixels);
    tempImg.resize(settings.width, settings.height);
    pixels = tempImg.getPixels();

    ofLogVerbose("ImageExporter") << "🔽 Downscale: " << renderWidth << "x" << renderHeight << " → "
                                  << settings.width << "x" << settings.height;
  }

  // 6. Créer le dossier parent si nécessaire
  std::filesystem::path filePath(path);
  if (filePath.has_parent_path()) {
    std::filesystem::create_directories(filePath.parent_path());
  }

  // 7. Sauvegarder l'image
  ofImage output;
  output.setFromPixels(pixels);

  if (output.save(path)) {
    ofLogNotice("ImageExporter") << "✅ Frame exportée: " << path;
    return true;
  } else {
    ofLogError("ImageExporter") << "❌ Échec sauvegarde: " << path;
    return false;
  }
}

std::pair<int, int> ImageExporter::calculateRenderSize(const ExportSettings& settings) const {
  int renderWidth = settings.width * settings.supersampling;
  int renderHeight = settings.height * settings.supersampling;
  return {renderWidth, renderHeight};
}

} // namespace render
