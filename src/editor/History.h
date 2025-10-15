#pragma once

#include "commands/Command.h"

#include <memory>
#include <vector>

namespace editor {

/**
 * @class History
 * @brief Gestionnaire d'historique pour undo/redo
 *
 * @details Gère deux piles (undo et redo) de commandes selon le pattern Command.
 *
 * Architecture :
 * - undoStack_ : Commandes exécutées (du plus ancien au plus récent)
 * - redoStack_ : Commandes annulées (disponibles pour redo)
 *
 * Flux typique :
 * 1. execute(cmd) → cmd->execute() + push undoStack_ + clear redoStack_
 * 2. undo() → pop undoStack_ → cmd->undo() → push redoStack_
 * 3. redo() → pop redoStack_ → cmd->execute() → push undoStack_
 *
 * @note Thread-safe : NON (à utiliser depuis le thread principal uniquement)
 */
class History {
public:
  History() = default;

  /**
   * @brief Exécute et enregistre une commande dans l'historique
   * @param cmd Commande à exécuter (ownership transféré)
   *
   * @pre cmd != nullptr
   * @post cmd est exécutée et dans undoStack_, redoStack_ est vidée
   *
   * @details Tente de fusionner avec la dernière commande via merge().
   * Si la fusion échoue, ajoute la commande normalement.
   *
   * @complexity O(1) si pas de merge, O(1) si merge réussit
   */
  void execute(std::unique_ptr<Command> cmd);

  /**
   * @brief Enregistre une commande DÉJÀ EXÉCUTÉE dans l'historique
   * @param cmd Commande déjà appliquée (ownership transféré)
   *
   * @pre cmd != nullptr
   * @post cmd est dans undoStack_ SANS être ré-exécutée, redoStack_ est vidée
   *
   * @details Utilisé par les Tools qui appliquent les transformations
   * pendant le drag, puis enregistrent la commande à la fin.
   *
   * @note Ne PAS utiliser pour des commandes non exécutées !
   *
   * @complexity O(1) si pas de merge, O(1) si merge réussit
   */
  void record(std::unique_ptr<Command> cmd);

  /**
   * @brief Annule la dernière commande exécutée
   * @pre canUndo() == true
   * @post Dernière commande déplacée de undoStack_ vers redoStack_
   *
   * @note Si canUndo() == false, ne fait rien
   */
  void undo();

  /**
   * @brief Refait la dernière commande annulée
   * @pre canRedo() == true
   * @post Dernière commande déplacée de redoStack_ vers undoStack_
   *
   * @note Si canRedo() == false, ne fait rien
   */
  void redo();

  /**
   * @brief Teste si undo est possible
   * @return true si undoStack_ contient au moins une commande
   */
  bool canUndo() const {
    return !undoStack_.empty();
  }

  /**
   * @brief Teste si redo est possible
   * @return true si redoStack_ contient au moins une commande
   */
  bool canRedo() const {
    return !redoStack_.empty();
  }

  /**
   * @brief Vide complètement l'historique
   * @post undoStack_ et redoStack_ sont vides
   *
   * @note Utilisé lors du chargement d'un nouveau projet
   */
  void clear();

  /**
   * @brief Définit la taille maximale de l'historique
   * @param size Nombre maximum de commandes dans undoStack_
   *
   * @details Quand undoStack_.size() > maxSize_, les plus anciennes
   * commandes sont supprimées automatiquement.
   *
   * @note Par défaut : 100 commandes
   */
  void setMaxSize(size_t size) {
    maxSize_ = size;
  }

  /**
   * @brief Obtient la taille maximale de l'historique
   * @return Taille maximale configurée
   */
  size_t getMaxSize() const {
    return maxSize_;
  }

  /**
   * @brief Obtient la pile undo (lecture seule)
   * @return Référence constante vers undoStack_
   *
   * @details Utilisé par UI pour afficher la liste des commandes.
   * L'ordre est : [0] = plus ancien, [size-1] = plus récent
   */
  const std::vector<std::unique_ptr<Command>>& getUndoStack() const {
    return undoStack_;
  }

  /**
   * @brief Obtient la pile redo (lecture seule)
   * @return Référence constante vers redoStack_
   */
  const std::vector<std::unique_ptr<Command>>& getRedoStack() const {
    return redoStack_;
  }

private:
  std::vector<std::unique_ptr<Command>> undoStack_;
  std::vector<std::unique_ptr<Command>> redoStack_;
  size_t maxSize_ = 100;
};

} // namespace editor
