#pragma once

#include "SceneObject.h"
#include "primitives/utils/Bounds2D.h"

#include <ofCamera.h>
#include <ofColor.h>
#include <unordered_set>
#include <vector>

namespace scene {

/**
 * @class SelectionManager
 * @brief Gestionnaire de sélection d'objets
 *
 * @details Gère la sélection simple et multiple d'objets de la scène.
 * Utilise un unordered_set pour des lookups O(1). Supporte :
 * - Sélection additive (Shift+Click)
 * - Sélection par rectangle (drag)
 * - Dessin des bounds de sélection
 *
 * @note Les objets sont stockés par pointeur raw (non-owning)
 */
class SelectionManager {
public:
  SelectionManager() = default;
  ~SelectionManager() = default;

  /**
   * @brief Sélectionne un objet
   * @param object Pointeur vers l'objet à sélectionner
   * @param addToSelection Si true, ajoute à la sélection (Shift+Click); sinon remplace
   * @post object->setSelected(true)
   * @complexity O(1) insertion dans unordered_set
   */
  void select(SceneObject* object, bool addToSelection = false);

  /**
   * @brief Désélectionne un objet
   * @param object Pointeur vers l'objet à désélectionner
   * @post object->setSelected(false)
   * @complexity O(1) suppression dans unordered_set
   */
  void deselect(SceneObject* object);

  /**
   * @brief Désélectionne tous les objets
   * @post selection_.empty() == true
   */
  void clearSelection();

  /**
   * @brief Sélectionne tous les objets fournis
   * @param objects Vecteur de pointeurs d'objets
   * @post Tous les objets sont marqués selected
   */
  void selectAll(const std::vector<SceneObject*>& objects);

  /**
   * @brief Test si un objet est sélectionné
   * @param object Pointeur vers l'objet
   * @return true si l'objet est dans selection_
   * @complexity O(1) lookup dans unordered_set
   */
  bool isSelected(const SceneObject* object) const;

  /**
   * @brief Test si au moins un objet est sélectionné
   * @return true si selection_ non vide
   */
  bool hasSelection() const {
    return !selection_.empty();
  }

  /**
   * @brief Nombre d'objets sélectionnés
   * @return Taille de selection_
   */
  size_t getSelectionCount() const {
    return selection_.size();
  }

  /**
   * @brief Accède au set de sélection (raw)
   * @return Référence const vers unordered_set
   */
  const std::unordered_set<SceneObject*>& getSelection() const {
    return selection_;
  }

  /**
   * @brief Obtient les objets sélectionnés sous forme de vecteur
   * @return Vecteur de pointeurs (copie du set)
   * @complexity O(n) avec n = nombre d'objets sélectionnés
   */
  std::vector<SceneObject*> getSelectedObjects() const;

  /**
   * @brief Obtient le premier objet sélectionné
   * @return Pointeur vers le premier objet (nullptr si aucun)
   */
  SceneObject* getFirst() const;

  /**
   * @brief Calcule l'AABB globale de la sélection
   * @return Boîte englobante 2D en coordonnées monde
   * @complexity O(n) avec n = nombre d'objets sélectionnés
   */
  scene::Bounds2D getSelectionBounds() const;

  /**
   * @brief Dessine les bounds des objets sélectionnés (2D)
   * @note Appelé après camera_.begin()
   */
  void draw() const;

  /**
   * @brief Dessine les bounds des objets sélectionnés (3D)
   * @param camera Référence vers la caméra active
   * @note Accepte ofCamera (base class) pour compatibilité LSP
   */
  void draw3D(const ofCamera& camera) const;

  /**
   * @brief Dessine la boîte englobante globale de la sélection
   * @param color Couleur de dessin (par défaut jaune)
   */
  void drawBounds(const ofColor& color = ofColor::yellow) const;

private:
  std::unordered_set<SceneObject*> selection_;

  void notifySelectionChanged();
};

} // namespace scene
