/**
 * @file ImageExporter.h
 * @brief Export d'une frame unique en haute résolution.
 */

#pragma once

#include <functional>
#include <string>

namespace render {

/**
 * @struct ExportSettings
 * @brief Configuration pour l'export d'images.
 */
struct ExportSettings {
  int width = 1920;           ///< Largeur finale (px)
  int height = 1080;          ///< Hauteur finale (px)
  int msaa = 4;               ///< Multi-sampling anti-aliasing (0, 2, 4, 8)
  int supersampling = 1;      ///< Supersampling (1=off, 2=2x, 4=4x)
  bool transparentBg = false; ///< Fond transparent (PNG seulement)
  std::string format = "png"; ///< Format ("png", "jpg")
};

/**
 * @class ImageExporter
 * @brief Exporte une frame unique vers un fichier image.
 * @details Utilise ofFbo pour rendre en haute résolution avec MSAA et supersampling.
 */
class ImageExporter {
public:
  /**
   * @brief Exporte une frame vers un fichier.
   * @param path Chemin de sortie (ex. "export/frame_0001.png")
   * @param settings Configuration export
   * @param renderFunc Lambda qui dessine la scène (appelée dans le FBO)
   * @return true si succès, false sinon
   * @pre renderFunc != nullptr
   * @post Fichier créé si succès
   */
  bool exportFrame(const std::string& path, const ExportSettings& settings, std::function<void()> renderFunc);

private:
  /**
   * @brief Calcule la résolution de rendu effective.
   * @param settings Configuration export
   * @return Largeur et hauteur incluant supersampling
   */
  std::pair<int, int> calculateRenderSize(const ExportSettings& settings) const;
};

} // namespace render
