/**
 * @file GroupManager.h
 * @brief Gestionnaire de groupes d'objets dans la scène
 * @date 2025-01-13
 */

#pragma once

#include <string>

// Forward declarations
namespace scene {
class SceneManager;
class SelectionManager;
class GroupNode;
} // namespace scene

namespace scene {

/**
 * @class GroupManager
 * @brief Responsable de la gestion hiérarchique des groupes d'objets
 *
 * @details Permet de :
 * - Créer des groupes à partir d'objets sélectionnés
 * - Dissoudre des groupes existants
 * - Gérer les hiérarchies parent/enfant
 *
 * @note Nécessite SceneManager::addChild() pour être pleinement fonctionnel
 */
class GroupManager {
public:
  /**
   * @brief Constructeur
   * @param sceneManager Référence au gestionnaire de scène
   * @param selectionManager Référence au gestionnaire de sélection
   */
  GroupManager(SceneManager& sceneManager, SelectionManager& selectionManager);

  /**
   * @brief Crée un groupe à partir des objets sélectionnés
   * @return Pointeur vers le groupe créé (nullptr si échec)
   * @pre Au moins 2 objets sélectionnés
   * @post Le groupe est créé avec une position moyenne
   * @note TODO: Nécessite d'adapter SceneManager pour supporter addChild()
   */
  GroupNode* groupSelectedObjects();

  /**
   * @brief Dissout un groupe (remonte les enfants au niveau parent)
   * @param group Groupe à dissoudre
   * @return true si succès
   * @post Les enfants du groupe sont ajoutés au parent du groupe
   * @post Le groupe est supprimé
   * @note TODO: Pas encore implémenté
   */
  bool ungroupObjects(GroupNode* group);

private:
  SceneManager& sceneManager_;
  SelectionManager& selectionManager_;
  int groupCounter_ = 1;
};

} // namespace scene
