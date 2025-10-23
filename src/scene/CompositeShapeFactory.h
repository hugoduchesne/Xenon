/**
 * @file CompositeShapeFactory.h
 * @brief Fabrique de formes vectorielles composées (assemblages de primitives).
 */

#pragma once

#include "SceneManager.h"
#include "SelectionManager.h"

#include <memory>
#include <string>
#include <vector>

namespace scene {

/**
 * @class CompositeShapeFactory
 * @brief Crée des formes composées prédéfinies (maison, arbre, bonhomme, etc.).
 * @details Chaque forme est un assemblage de primitives 2D groupées.
 */
class CompositeShapeFactory {
public:
  /**
   * @brief Crée une maison (rectangle + triangle + porte + fenêtres).
   * @param sceneManager Gestionnaire de scène
   * @param position Position du centre de la forme
   * @param scale Échelle globale (1.0 = taille par défaut)
   * @return Liste des objets créés (déjà ajoutés à la scène)
   * @details Maison = Rectangle (base) + Triangle (toit) + Rectangle (porte) + 2×Rectangle (fenêtres)
   */
  static std::vector<SceneObject*>
  createHouse(SceneManager& sceneManager, const glm::vec3& position = glm::vec3(0, 0, 0), float scale = 1.0f);

  /**
   * @brief Crée un arbre (rectangle + ellipse).
   * @param sceneManager Gestionnaire de scène
   * @param position Position du centre de la forme
   * @param scale Échelle globale
   * @return Liste des objets créés
   * @details Arbre = Rectangle (tronc) + Ellipse (feuillage)
   */
  static std::vector<SceneObject*>
  createTree(SceneManager& sceneManager, const glm::vec3& position = glm::vec3(0, 0, 0), float scale = 1.0f);

  /**
   * @brief Crée un bonhomme (ellipse + rectangles).
   * @param sceneManager Gestionnaire de scène
   * @param position Position du centre de la forme
   * @param scale Échelle globale
   * @return Liste des objets créés
   * @details Bonhomme = Ellipse (tête) + Rectangle (corps) + 4×Rectangle (membres)
   */
  static std::vector<SceneObject*> createStickman(SceneManager& sceneManager,
                                                  const glm::vec3& position = glm::vec3(0, 0, 0),
                                                  float scale = 1.0f);

  /**
   * @brief Crée une voiture (rectangles + ellipses).
   * @param sceneManager Gestionnaire de scène
   * @param position Position du centre de la forme
   * @param scale Échelle globale
   * @return Liste des objets créés
   * @details Voiture = Rectangle (carrosserie) + 2×Ellipse (roues) + Rectangle (fenêtre)
   */
  static std::vector<SceneObject*>
  createCar(SceneManager& sceneManager, const glm::vec3& position = glm::vec3(0, 0, 0), float scale = 1.0f);

  /**
   * @brief Crée une fleur (ellipse + rectangles).
   * @param sceneManager Gestionnaire de scène
   * @param position Position du centre de la forme
   * @param scale Échelle globale
   * @return Liste des objets créés
   * @details Fleur = Rectangle (tige) + 5×Ellipse (pétales) + Ellipse (centre)
   */
  static std::vector<SceneObject*> createFlower(SceneManager& sceneManager,
                                                const glm::vec3& position = glm::vec3(0, 0, 0),
                                                float scale = 1.0f);

private:
  /**
   * @brief Génère un nom unique pour une forme composée.
   * @param baseName Nom de base (ex: "Maison")
   * @return Nom unique (ex: "Maison 1", "Maison 2")
   */
  static std::string generateName(const std::string& baseName);

  static int houseCounter_;
  static int treeCounter_;
  static int stickmanCounter_;
  static int carCounter_;
  static int flowerCounter_;
};

} // namespace scene
