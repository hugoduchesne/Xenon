#pragma once

#include "Command.h"
#include "scene/SceneObject.h"

#include <glm/glm.hpp>
#include <unordered_map>
#include <vector>

namespace editor {

/**
 * @enum TransformType
 * @brief Type de transformation
 */
enum class TransformType {
  Move,   ///< Translation
  Rotate, ///< Rotation
  Scale   ///< Mise à l'échelle
};

/**
 * @class TransformCommand
 * @brief Commande de transformation d'objets (Move/Rotate/Scale)
 *
 * @details Commande unifiée pour les 3 types de transformations.
 * Support de la fusion pour drags continus (merge).
 *
 * Architecture :
 * - Sauvegarde l'état initial de tous les objets affectés
 * - Applique le delta lors de execute()
 * - Restaure l'état initial lors de undo()
 * - Fusionne avec des transformations successives (merge)
 *
 * Exemple d'utilisation :
 * ```cpp
 * auto cmd = std::make_unique<TransformCommand>(
 *   TransformType::Move,
 *   selectionManager.getSelection(),
 *   glm::vec3(10, 0, 0)  // Delta de +10 en X
 * );
 * history.execute(std::move(cmd));
 * ```
 *
 * @note La fusion fonctionne uniquement si :
 * - Même type de transformation
 * - Mêmes objets affectés
 * - Commandes consécutives
 */
class TransformCommand : public Command {
public:
  /**
   * @brief Construit une commande de transformation
   * @param type Type de transformation (Move/Rotate/Scale)
   * @param objects Liste des objets à transformer
   * @param delta Delta de transformation à appliquer
   *
   * @pre objects non vide
   * @post État initial de chaque objet sauvegardé
   *
   * @deprecated Utiliser le constructeur avec initialStates explicites
   */
  TransformCommand(TransformType type,
                   const std::vector<scene::SceneObject*>& objects,
                   const glm::vec3& delta);

  /**
   * @brief Construit une commande de transformation avec états initiaux explicites
   * @param type Type de transformation (Move/Rotate/Scale)
   * @param objects Liste des objets à transformer
   * @param initialStates États initiaux de chaque objet AVANT transformation
   * @param delta Delta de transformation à appliquer
   *
   * @pre objects non vide
   * @pre initialStates contient tous les objets de objects
   * @post États initiaux sauvegardés depuis initialStates (pas depuis état actuel)
   *
   * @note Utilisé par les Tools qui appliquent les transformations pendant le drag
   */
  TransformCommand(TransformType type,
                   const std::vector<scene::SceneObject*>& objects,
                   const std::unordered_map<scene::SceneObject*, glm::vec3>& initialStates,
                   const glm::vec3& delta);

  void execute() override;
  void undo() override;
  bool merge(const Command* other) override;
  std::string getLabel() const override;

private:
  TransformType type_;
  std::vector<scene::SceneObject*> objects_;
  glm::vec3 delta_;

  // États initiaux sauvegardés
  std::unordered_map<scene::SceneObject*, glm::vec3> initialStates_;

  // Helpers
  glm::vec3 getObjectState(scene::SceneObject* obj) const;
  void setObjectState(scene::SceneObject* obj, const glm::vec3& state);
  std::string getTypeName() const;
};

} // namespace editor
