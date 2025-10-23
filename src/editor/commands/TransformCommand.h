#pragma once

#include "Command.h"
#include "scene/SceneObject.h"

#include <glm/glm.hpp>
#include <string>
#include <unordered_map>
#include <vector>

// Forward declaration
namespace scene {
class SceneManager;
}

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
   * @param sceneManager Gestionnaire de scène (pour retrouver les objets)
   * @param objects Liste des objets à transformer
   * @param delta Delta de transformation à appliquer
   *
   * @pre objects non vide
   * @post État initial de chaque objet sauvegardé
   *
   * @deprecated Utiliser le constructeur avec initialStates explicites
   */
  TransformCommand(TransformType type,
                   scene::SceneManager& sceneManager,
                   const std::vector<scene::SceneObject*>& objects,
                   const glm::vec3& delta);

  /**
   * @brief Construit une commande de transformation avec états initiaux explicites
   * @param type Type de transformation (Move/Rotate/Scale)
   * @param sceneManager Gestionnaire de scène (pour retrouver les objets)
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
                   scene::SceneManager& sceneManager,
                   const std::vector<scene::SceneObject*>& objects,
                   const std::unordered_map<scene::SceneObject*, glm::vec3>& initialStates,
                   const glm::vec3& delta);

  void execute() override;
  void undo() override;
  bool merge(const Command* other) override;
  std::string getLabel() const override;

private:
  TransformType type_;
  scene::SceneManager& sceneManager_;    // ✅ Pour retrouver les objets par nom
  std::vector<std::string> objectNames_; // ✅ Noms au lieu de pointeurs bruts
  glm::vec3 delta_;

  // États initiaux sauvegardés (par nom d'objet au lieu de pointeur)
  std::unordered_map<std::string, glm::vec3> initialStates_;

  // Helpers
  glm::vec3 getObjectState(scene::SceneObject* obj) const;
  void setObjectState(scene::SceneObject* obj, const glm::vec3& state);
  std::string getTypeName() const;
};

} // namespace editor
