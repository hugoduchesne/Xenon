#pragma once

#include "Command.h"
#include "scene/SceneManager.h"
#include "scene/SceneObject.h"
#include "scene/SelectionManager.h"

#include <memory>
#include <string>
#include <vector>

namespace editor {

/**
 * @class DeleteObjectCommand
 * @brief Commande de suppression d'objet(s) de la scène
 *
 * @details Gère l'ownership des objets supprimés selon le contexte :
 * - Pendant execute() : Command possède les objets (extraits de la scène)
 * - Pendant undo() : SceneManager possède les objets (restaurés)
 *
 * Flux d'ownership :
 * 1. Construction : Sauvegarde des pointeurs vers objets à supprimer
 * 2. execute() : Extrait ownership depuis SceneManager → deletedObjects_
 * 3. undo() : Restaure objets dans SceneManager, récupère pointeurs
 * 4. redo() (= execute()) : Re-extrait ownership
 *
 * Support multi-sélection :
 * - Peut supprimer plusieurs objets en une seule commande
 * - Restaure la sélection lors du undo
 *
 * @note Les objets sont définitivement détruits quand la commande sort de l'historique
 */
class DeleteObjectCommand : public Command {
public:
  /**
   * @brief Construit une commande de suppression
   * @param sceneManager Référence vers SceneManager
   * @param selectionManager Référence vers SelectionManager
   * @param objects Liste des objets à supprimer
   *
   * @pre sceneManager != nullptr
   * @pre selectionManager != nullptr
   * @pre objects non vide
   * @post Pointeurs vers objets sauvegardés
   */
  DeleteObjectCommand(scene::SceneManager& sceneManager,
                      scene::SelectionManager& selectionManager,
                      const std::vector<scene::SceneObject*>& objects);

  void execute() override;
  void undo() override;
  std::string getLabel() const override;

private:
  scene::SceneManager& sceneManager_;
  scene::SelectionManager& selectionManager_;

  std::vector<scene::SceneObject*> objectPtrs_;                     ///< Pointeurs pendant undo
  std::vector<std::unique_ptr<scene::SceneObject>> deletedObjects_; ///< Ownership pendant execute
};

} // namespace editor
