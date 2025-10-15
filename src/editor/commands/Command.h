#pragma once

#include <memory>
#include <string>

namespace editor {

/**
 * @class Command
 * @brief Interface de base pour toutes les commandes (Command Pattern)
 *
 * @details Toutes les commandes d'édition doivent hériter de cette interface
 * pour supporter undo/redo. Chaque commande encapsule une action réversible.
 *
 * Cycle de vie typique :
 * 1. Construction avec état initial/final
 * 2. execute() - Applique la commande
 * 3. undo() - Annule la commande
 * 4. (Optionnel) merge() - Fusionne avec commande suivante
 *
 * @note Utilise le pattern Command pour historique undo/redo
 */
class Command {
public:
  virtual ~Command() = default;

  /**
   * @brief Exécute la commande
   * @post L'état de la scène reflète la commande exécutée
   */
  virtual void execute() = 0;

  /**
   * @brief Annule la commande
   * @pre La commande a été exécutée
   * @post L'état de la scène est restauré à l'état pré-execute()
   */
  virtual void undo() = 0;

  /**
   * @brief Tente de fusionner avec une autre commande
   * @param other Commande à fusionner (plus récente)
   * @return true si fusion réussie, false sinon
   *
   * @details Utilisé pour fusionner des drags continus en une seule commande.
   * Par exemple, 10 MoveCommand successives lors d'un drag deviennent 1 seule.
   *
   * La fusion réussit si :
   * - Les deux commandes sont du même type
   * - Elles affectent les mêmes objets
   * - Elles sont consécutives dans le temps
   *
   * @note Par défaut, retourne false (pas de fusion)
   */
  virtual bool merge(const Command* other) {
    (void) other; // Éviter warning unused
    return false;
  }

  /**
   * @brief Obtient le label de la commande pour affichage UI
   * @return Description lisible (ex: "Move Cube 1", "Delete 3 objects")
   *
   * @details Utilisé dans le panel History pour afficher la liste des commandes.
   */
  virtual std::string getLabel() const = 0;
};

} // namespace editor
