#pragma once

#include "2d/Ellipse2D.h"
#include "2d/Line2D.h"
#include "2d/Polygon2D.h"
#include "2d/Rectangle2D.h"
#include "2d/Star2D.h"
#include "2d/Triangle2D.h"
#include "3d/Cube3D.h"
#include "3d/Sphere3D.h"

#include <memory>
#include <string>

namespace primitives {

/**
 * @class PrimitiveFactory
 * @brief Factory pour la création de primitives 2D et 3D avec validation
 *
 * @details Centralise la création de toutes les primitives géométriques.
 * Avantages :
 * - Découplage : Application ne dépend pas des types concrets
 * - Validation : paramètres vérifiés à la création
 * - Extensibilité : ajouter une primitive = modifier 1 fichier
 * - Consistance : nommage et paramètres par défaut uniformes
 *
 * @note Toutes les méthodes retournent std::unique_ptr pour transfert de propriété clair
 */
class PrimitiveFactory {
public:
  // ========== PRIMITIVES 2D ==========

  /**
   * @brief Crée un rectangle 2D
   * @param width Largeur (doit être > 0)
   * @param height Hauteur (doit être > 0)
   * @param name Nom de l'objet (optionnel)
   * @return unique_ptr vers Rectangle2D créé
   * @throws std::invalid_argument si width ou height <= 0
   */
  static std::unique_ptr<scene::Rectangle2D>
  createRectangle(float width, float height, const std::string& name = "Rectangle");

  /**
   * @brief Crée une ellipse 2D
   * @param radiusX Rayon horizontal (doit être > 0)
   * @param radiusY Rayon vertical (doit être > 0)
   * @param name Nom de l'objet (optionnel)
   * @return unique_ptr vers Ellipse2D créée
   * @throws std::invalid_argument si radiusX ou radiusY <= 0
   */
  static std::unique_ptr<scene::Ellipse2D>
  createEllipse(float radiusX, float radiusY, const std::string& name = "Ellipse");

  /**
   * @brief Crée un polygone régulier 2D
   * @param numSides Nombre de côtés (doit être >= 3)
   * @param radius Rayon (doit être > 0)
   * @param name Nom de l'objet (optionnel)
   * @return unique_ptr vers Polygon2D créé
   * @throws std::invalid_argument si numSides < 3 ou radius <= 0
   */
  static std::unique_ptr<scene::Polygon2D>
  createPolygon(int numSides, float radius, const std::string& name = "Polygon");

  /**
   * @brief Crée une étoile 2D
   * @param numBranches Nombre de branches (doit être >= 3)
   * @param outerRadius Rayon extérieur (doit être > 0)
   * @param innerRadius Rayon intérieur (doit être > 0 et < outerRadius)
   * @param name Nom de l'objet (optionnel)
   * @return unique_ptr vers Star2D créée
   * @throws std::invalid_argument si paramètres invalides
   */
  static std::unique_ptr<scene::Star2D>
  createStar(int numBranches, float outerRadius, float innerRadius, const std::string& name = "Star");

  /**
   * @brief Crée un triangle équilatéral 2D
   * @param size Taille du côté (doit être > 0)
   * @param name Nom de l'objet (optionnel)
   * @return unique_ptr vers Triangle2D créé
   * @throws std::invalid_argument si size <= 0
   */
  static std::unique_ptr<scene::Triangle2D> createTriangle(float size, const std::string& name = "Triangle");

  /**
   * @brief Crée une ligne 2D
   * @param length Longueur (doit être > 0)
   * @param name Nom de l'objet (optionnel)
   * @return unique_ptr vers Line2D créée
   * @throws std::invalid_argument si length <= 0
   */
  static std::unique_ptr<scene::Line2D> createLine(float length, const std::string& name = "Line");

  // ========== PRIMITIVES 3D ==========

  /**
   * @brief Crée une sphère 3D
   * @param radius Rayon (doit être > 0)
   * @param resolution Résolution du maillage (doit être >= 4)
   * @param name Nom de l'objet (optionnel)
   * @return unique_ptr vers Sphere3D créée
   * @throws std::invalid_argument si radius <= 0 ou resolution < 4
   */
  static std::unique_ptr<scene::Sphere3D>
  createSphere(float radius, int resolution = 32, const std::string& name = "Sphere");

  /**
   * @brief Crée un cube 3D
   * @param size Taille du côté (doit être > 0)
   * @param name Nom de l'objet (optionnel)
   * @return unique_ptr vers Cube3D créé
   * @throws std::invalid_argument si size <= 0
   */
  static std::unique_ptr<scene::Cube3D> createCube(float size, const std::string& name = "Cube");

private:
  // Helpers de validation
  static void validatePositive(float value, const std::string& paramName);
  static void validatePositiveInt(int value, const std::string& paramName);
  static void validateRange(float value, float min, float max, const std::string& paramName);
};

} // namespace primitives
