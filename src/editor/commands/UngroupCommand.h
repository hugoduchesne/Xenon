#pragma once

#include "Command.h"
#include "scene/GroupManager.h"
#include "scene/GroupNode.h"
#include "scene/SceneManager.h"
#include "scene/SceneObject.h"
#include "scene/SelectionManager.h"

#include <string>
#include <vector>

namespace editor {

/**
 * @class UngroupCommand
 * @brief Commande de dissolution d'un groupe
 *
 * @details Inverse de GroupCommand. Délègue la logique à GroupManager qui gère :
 * - Extraction des enfants du groupe
 * - Calcul des transformations mondiales
 * - Ajout des enfants à la scène root
 * - Suppression du groupe
 * - Mise à jour de la sélection
 *
 * Flux :
 * 1. Construction : Sauvegarde le pointeur vers le groupe
 * 2. execute() : Appelle GroupManager::ungroupObjects()
 * 3. undo() : Regroupe les objets extraits (via GroupManager::groupSelectedObjects())
 *
 * @note Le undo() de UngroupCommand doit recréer le groupe exactement comme avant
 */
class UngroupCommand : public Command {
public:
  /**
   * @brief Construit une commande de dégroupement
   * @param groupManager Référence vers GroupManager
   * @param sceneManager Référence vers SceneManager
   * @param selectionManager Référence vers SelectionManager
   * @param group Groupe à dissoudre
   *
   * @pre group != nullptr
   * @post Pointeur vers groupe sauvegardé
   */
  UngroupCommand(scene::GroupManager& groupManager,
                 scene::SceneManager& sceneManager,
                 scene::SelectionManager& selectionManager,
                 scene::GroupNode* group);

  void execute() override;
  void undo() override;
  std::string getLabel() const override;

private:
  scene::GroupManager& groupManager_;
  scene::SceneManager& sceneManager_;
  scene::SelectionManager& selectionManager_;
  scene::GroupNode* group_;                           ///< Groupe à dissoudre
  std::vector<scene::SceneObject*> extractedObjects_; ///< Objets extraits lors de execute()
  std::string groupName_;                             ///< Nom du groupe original
};

} // namespace editor
