/**
 * @file GridSampler.h
 * @brief Échantillonneur en grille régulière (découpe image en NxM tuiles).
 */

#pragma once

#include "ofPixels.h"
#include "ofRectangle.h"

#include <vector>

namespace sampling {

/**
 * @struct GridSample
 * @brief Échantillon d'une tuile de grille.
 */
struct GridSample {
  int row;            ///< Ligne (0-based)
  int col;            ///< Colonne (0-based)
  ofRectangle region; ///< Région source en pixels (x, y, width, height)
  ofPixels pixels;    ///< Pixels de la tuile
};

/**
 * @struct GridSettings
 * @brief Configuration pour échantillonnage en grille.
 */
struct GridSettings {
  int rows = 5;         ///< Nombre de lignes
  int cols = 5;         ///< Nombre de colonnes
  float spacing = 0.0f; ///< Espacement entre tuiles (en pixels de sortie)
};

/**
 * @class GridSampler
 * @brief Découpe une image en grille régulière de NxM tuiles.
 *
 * @details Exemple :
 * ```cpp
 * ofImage source;
 * source.load("photo.jpg");
 *
 * GridSettings settings;
 * settings.rows = 5;
 * settings.cols = 5;
 *
 * auto samples = GridSampler::sample(source.getPixels(), settings);
 * // samples contient 25 tuiles de 200x200 px (si image 1000x1000)
 * ```
 */
class GridSampler {
public:
  /**
   * @brief Échantillonne une image en grille régulière.
   * @param source Pixels source
   * @param settings Configuration grille
   * @return Vecteur de tuiles (rows × cols échantillons)
   * @pre source est alloué et non vide
   * @post Retourne rows*cols échantillons
   */
  static std::vector<GridSample> sample(const ofPixels& source, const GridSettings& settings);

  /**
   * @brief Calcule la taille d'une tuile (en pixels source).
   * @param sourceWidth Largeur image source
   * @param sourceHeight Hauteur image source
   * @param settings Configuration grille
   * @return {tileWidth, tileHeight}
   */
  static std::pair<int, int>
  calculateTileSize(int sourceWidth, int sourceHeight, const GridSettings& settings);
};

} // namespace sampling
