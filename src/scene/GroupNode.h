/**
 * @file GroupNode.h
 * @brief Node invisible pour regrouper d'autres objets
 */

#pragma once

#include "SceneObject.h"
#include "primitives/utils/Bounds3D.h"

namespace scene {

/**
 * @class GroupNode
 * @brief Node de regroupement logique (invisible)
 *
 * @details Node spécial qui ne dessine rien lui-même mais sert à organiser
 * hiérarchiquement d'autres objets. Utilisé pour :
 * - Grouper des objets ensemble
 * - Appliquer des transformations à plusieurs objets simultanément
 * - Organiser la scène logiquement (ex: "Bâtiment", "Personnage")
 *
 * Comportements :
 * - draw() ne fait rien (node invisible)
 * - update() ne fait rien (pas de logique propre)
 * - getBounds() retourne l'union des bounds de tous les enfants
 * - hitTest() teste tous les enfants récursivement
 *
 * Cas d'usage :
 * ```cpp
 * auto house = std::make_unique<GroupNode>("Maison");
 * house->addChild(createCube()); // Murs
 * house->addChild(createCube()); // Toit
 * house->setLocalPosition(glm::vec3(100, 200, 0));
 * // → Déplacer "Maison" déplace tous les enfants
 * ```
 *
 * @note Les GroupNodes peuvent être imbriqués (groupes de groupes)
 */
class GroupNode : public SceneObject {
public:
  /**
   * @brief Constructeur
   * @param name Nom du groupe (ex: "Maison", "Personnage")
   */
  explicit GroupNode(const std::string& name = "Group");

  /**
   * @brief Destructeur virtuel
   */
  ~GroupNode() override = default;

  /**
   * @brief Mise à jour (ne fait rien pour un groupe)
   * @param deltaTime Temps écoulé (ignoré)
   * @note Les enfants sont mis à jour par le système de scène
   */
  void update(float deltaTime) override;

  /**
   * @brief Rendu (ne dessine rien, node invisible)
   * @note Les enfants sont rendus par le système de scène
   */
  void draw() const override;

  // Métadonnées de type (Lot F)
  std::string getTypeIcon() const override {
    return "Group";
  }

  ofColor getTypeColor() const override {
    return ofColor::gray;
  }

  /**
   * @brief Calcule les bounds du groupe (union des enfants)
   * @return Bounds3D englobant tous les enfants
   * @note Si aucun enfant : retourne bounds invalides
   * @complexity O(n) avec n = nombre d'enfants directs
   */
  Bounds3D getBounds() const;

  /**
   * @brief Teste si un point touche le groupe ou un de ses enfants
   * @param worldPoint Point en coordonnées monde (2D projeté en 3D)
   * @return true si un enfant est touché
   * @complexity O(n) avec n = nombre d'enfants
   * @note Teste les enfants de l'avant vers l'arrière (z-order)
   */
  bool hitTest(glm::vec2 worldPoint) const;

  /**
   * @brief Teste si un rayon 3D intersecte le groupe (meilleur pour picking 3D)
   * @param rayOrigin Origine du rayon en coordonnées monde
   * @param rayDir Direction du rayon (normalisée) en coordonnées monde
   * @return true si le rayon intersecte la bounding box du groupe
   * @note Utilise ray-box intersection pour un picking 3D précis
   */
  bool hitTestRay(const glm::vec3& rayOrigin, const glm::vec3& rayDir) const;

  /**
   * @brief Teste si le groupe est vide
   * @return true si aucun enfant
   */
  bool isEmpty() const noexcept {
    return !hasChildren();
  }

  /**
   * @brief Dessine la bounding box 3D du groupe
   * @param color Couleur de la bounding box
   */
  void drawBounds(const ofColor& color) const;
};

} // namespace scene
