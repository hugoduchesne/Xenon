#pragma once

#include "Command.h"
#include "scene/GroupManager.h"
#include "scene/GroupNode.h"
#include "scene/SceneObject.h"
#include "scene/SelectionManager.h"

#include <string>
#include <vector>

namespace editor {

/**
 * @class GroupCommand
 * @brief Commande de création d'un groupe d'objets
 *
 * @details Délègue la logique à GroupManager qui gère :
 * - Création du GroupNode
 * - Transfert des objets comme enfants
 * - Calcul de la position du groupe
 * - Mise à jour de la sélection
 *
 * Flux :
 * 1. Construction : Sauvegarde liste des objets à grouper
 * 2. execute() : Appelle GroupManager::groupSelectedObjects()
 * 3. undo() : Appelle GroupManager::ungroupObjects()
 *
 * @note GroupManager::groupSelectedObjects() et ungroupObjects()
 * sont déjà implémentés en Feature #4
 */
class GroupCommand : public Command {
public:
  /**
   * @brief Construit une commande de groupement
   * @param groupManager Référence vers GroupManager
   * @param selectionManager Référence vers SelectionManager
   * @param objectsToGroup Liste des objets à grouper
   *
   * @pre objectsToGroup.size() >= 2
   * @post Liste d'objets sauvegardée
   */
  GroupCommand(scene::GroupManager& groupManager,
               scene::SceneManager& sceneManager,
               scene::SelectionManager& selectionManager,
               const std::vector<scene::SceneObject*>& objectsToGroup);

  void execute() override;
  void undo() override;
  std::string getLabel() const override;

private:
  scene::GroupManager& groupManager_;
  scene::SceneManager& sceneManager_;
  scene::SelectionManager& selectionManager_;
  std::vector<std::string> objectNames_; ///< Noms des objets à grouper (au lieu de pointeurs)
  std::string groupName_;                ///< Nom du groupe créé
};

} // namespace editor
