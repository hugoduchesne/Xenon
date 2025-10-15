#pragma once

#include "Command.h"
#include "scene/SceneManager.h"
#include "scene/SceneObject.h"

#include <memory>
#include <string>

namespace editor {

/**
 * @class CreateObjectCommand
 * @brief Commande de création d'objet dans la scène
 *
 * @details Gère l'ownership de l'objet créé selon le contexte :
 * - Pendant execute() : SceneManager possède l'objet
 * - Pendant undo() : Command possède l'objet (extrait de la scène)
 *
 * Flux d'ownership :
 * 1. Construction : Command possède object_ (unique_ptr)
 * 2. execute() : Transfert vers SceneManager, garde objectPtr_ (raw)
 * 3. undo() : Récupère ownership depuis SceneManager
 * 4. redo() (= execute()) : Retransfert vers SceneManager
 *
 * @note L'objet est détruit uniquement quand la commande sort de l'historique
 */
class CreateObjectCommand : public Command {
public:
  /**
   * @brief Construit une commande de création
   * @param sceneManager Référence vers SceneManager
   * @param object Objet à créer (ownership transféré)
   *
   * @pre sceneManager != nullptr
   * @pre object != nullptr
   * @post Command possède object_
   */
  CreateObjectCommand(scene::SceneManager& sceneManager, std::unique_ptr<scene::SceneObject> object);

  void execute() override;
  void undo() override;
  std::string getLabel() const override;

private:
  scene::SceneManager& sceneManager_;
  std::unique_ptr<scene::SceneObject> object_; ///< Ownership pendant undo
  scene::SceneObject* objectPtr_ = nullptr;    ///< Pointeur raw pendant execute
};

} // namespace editor
