/**
 * @file SceneFactory.h
 * @brief Factory pour créer des objets de scène et des scènes de démonstration
 * @date 2025-01-13
 */

#pragma once

#include <glm/glm.hpp>
#include <string>

// Forward declarations
namespace scene {
class SceneManager;
class SelectionManager;
class SceneObject;
} // namespace scene

namespace scene {

/**
 * @class SceneFactory
 * @brief Responsable de la création d'objets de scène et de scènes complètes
 *
 * @details Encapsule toute la logique de création d'objets via PrimitiveFactory
 * et la configuration de scènes de démonstration.
 *
 * @note Utilise PrimitiveFactory en interne pour créer les primitives
 */
class SceneFactory {
public:
  /**
   * @brief Constructeur
   * @param sceneManager Référence au gestionnaire de scène
   * @param selectionManager Référence au gestionnaire de sélection
   */
  SceneFactory(SceneManager& sceneManager, SelectionManager& selectionManager);

  /**
   * @brief Crée un objet de scène à une position donnée
   * @param type Type d'objet ("Rectangle2D", "Ellipse2D", "Sphere3D", etc.)
   * @param position Position 2D de création (centre de l'écran par défaut)
   * @return Pointeur vers l'objet créé (nullptr si échec)
   * @post L'objet est ajouté à la scène et sélectionné
   */
  SceneObject* createObject(const std::string& type, glm::vec2 position);

  /**
   * @brief Crée une scène de démonstration avec plusieurs objets
   * @post La scène contient des rectangles, ellipses, étoiles, sphère et cube
   */
  void createDemoScene();

private:
  SceneManager& sceneManager_;
  SelectionManager& selectionManager_;
};

} // namespace scene
