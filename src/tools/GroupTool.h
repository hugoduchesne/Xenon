/**
 * @file GroupTool.h
 * @brief Outil pour créer et gérer des groupes d'objets
 * @date 2025-01-13
 *
 * @warning ⚠️ STATUS: INCOMPLETE - Non utilisé actuellement
 * @todo Implémenter createGroupFromSelection() et dissolveGroup()
 * @todo Adapter SceneManager pour supporter addChild() et parentage
 * @todo Enregistrer GroupTool dans Application::setupTools()
 * @note Code conservé pour référence future (Lot D - Scene Graph Hiérarchique)
 */

#pragma once

#include "Tool.h"

namespace scene {
class SceneManager;
class SelectionManager;
class GroupNode;
} // namespace scene

namespace tools {

/**
 * @class GroupTool
 * @brief Outil pour regrouper/dissoudre des objets sélectionnés
 *
 * @details Permet de :
 * - Créer un groupe à partir d'objets sélectionnés
 * - Dissoudre un groupe existant
 * - Ajouter/retirer des objets d'un groupe
 *
 * Workflow :
 * 1. Sélectionner plusieurs objets (SelectionManager)
 * 2. Cliquer sur "Group" → crée un GroupNode parent
 * 3. Les transforms des objets deviennent locales au groupe
 *
 * @note Pas d'interaction souris directe, déclenché par bouton UI
 */
class GroupTool : public Tool {
public:
  /**
   * @brief Constructeur
   * @param sceneManager Référence au gestionnaire de scène
   * @param selectionManager Référence au gestionnaire de sélection
   */
  GroupTool(scene::SceneManager& sceneManager, scene::SelectionManager& selectionManager);

  ~GroupTool() override = default;

  // Interface Tool (pas d'interaction souris pour GroupTool)
  void onMouseDown(glm::vec2 screenPos, glm::vec2 worldPos, const core::Modifiers& mods) override;
  void onMouseMove(glm::vec2 worldPos, const core::Modifiers& mods) override;
  void onMouseUp(glm::vec2 worldPos, const core::Modifiers& mods) override;
  void update(float deltaTime) override;
  void draw() override;

  /**
   * @brief Crée un groupe à partir des objets sélectionnés
   * @return Pointeur vers le groupe créé (nullptr si échec)
   * @pre Au moins 2 objets sélectionnés
   * @post Les objets sélectionnés deviennent enfants du nouveau groupe
   * @note Le groupe prend la position moyenne des objets
   */
  scene::GroupNode* createGroupFromSelection();

  /**
   * @brief Dissout un groupe (remonte les enfants au niveau parent)
   * @param group Groupe à dissoudre
   * @return true si succès
   * @post Les enfants du groupe sont ajoutés au parent du groupe
   * @post Le groupe est supprimé
   */
  bool dissolveGroup(scene::GroupNode* group);

  /**
   * @brief Teste si la sélection actuelle peut être groupée
   * @return true si au moins 2 objets sélectionnés
   */
  bool canCreateGroup() const;

private:
  scene::SceneManager& sceneManager_;
  scene::SelectionManager& selectionManager_;
};

} // namespace tools
