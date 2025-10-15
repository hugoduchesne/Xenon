/**
 * @file SceneObject.h
 * @brief Hiérarchie des objets de scène (interface abstraite avec SceneNode)
 * @date 2025-01-13
 */

#pragma once

#include "SceneNode.h"
#include "ofColor.h"

#include <glm/glm.hpp>
#include <memory>
#include <string>

namespace scene {

/**
 * @class SceneObject
 * @brief Classe de base pour tous les objets de la scène (hérite de SceneNode)
 *
 * @details Combine la hiérarchie de SceneNode avec l'interface des objets de scène :
 * - Hiérarchie parent/enfants (via SceneNode)
 * - Transformations locales/mondiales (via SceneNode)
 * - Cycle de vie (update/draw)
 * - Hit testing (sélection)
 * - Métadonnées (visibilité, sélection)
 *
 * API de compatibilité 2D :
 * - getPosition/setPosition (2D) : projette/injecte depuis position3D (z=0)
 * - getRotation/setRotation (2D) : projette/injecte depuis rotationZ
 * - getScale/setScale (2D) : projette/injecte depuis scale XY
 *
 * Hiérarchie : SceneObject → Object2D/Object3D → formes concrètes
 *                          → GroupNode (groupes invisibles)
 */
class SceneObject : public SceneNode {
public:
  /**
   * @brief Constructeur
   * @param name Nom de l'objet (pour debug/UI)
   */
  explicit SceneObject(const std::string& name = "Object");

  /**
   * @brief Destructeur virtuel
   */
  ~SceneObject() override = default;

  /**
   * @brief Mise à jour logique de l'objet
   * @param deltaTime Temps écoulé depuis la dernière frame (secondes)
   * @note Appelé chaque frame, ne doit pas allouer de mémoire
   */
  virtual void update(float deltaTime) = 0;

  /**
   * @brief Rendu visuel de l'objet
   * @pre OpenGL/OF context actif
   * @note Appelé chaque frame, ne doit pas allouer de mémoire
   */
  virtual void draw() const = 0;

  /**
   * @brief Test de collision avec un point monde
   * @param worldPoint Point en coordonnées monde (2D)
   * @return true si le point intersecte l'objet
   * @complexity Dépend de l'implémentation (AABB = O(1), polygone = O(n))
   */
  virtual bool hitTest(glm::vec2 worldPoint) const = 0;
  // ========== API de Compatibilité 2D (projections depuis SceneNode 3D) ==========

  /**
   * @brief Obtient la position 2D de l'objet (projection XY)
   * @return Position en coordonnées monde (localPosition_.xy)
   * @note Équivalent à getLocalPosition().xy
   */
  virtual glm::vec2 getPosition() const;

  /**
   * @brief Définit la position 2D de l'objet (modifie X et Y, Z reste inchangé)
   * @param position Nouvelle position 2D
   * @note Équivalent à setLocalPosition(vec3(position, localPosition_.z))
   */
  virtual void setPosition(glm::vec2 position);

  /**
   * @brief Obtient la rotation de l'objet (2D, autour de Z)
   * @return Angle en radians (rotation autour de Z)
   * @note Équivalent à getLocalRotation().z
   */
  virtual float getRotation() const;

  /**
   * @brief Définit la rotation de l'objet (2D, autour de Z)
   * @param rotation Angle en radians (rotation autour de Z)
   * @note Équivalent à setLocalRotation(vec3(0, 0, rotation))
   */
  virtual void setRotation(float rotation);

  /**
   * @brief Obtient l'échelle de l'objet (2D, XY)
   * @return Facteurs d'échelle (X, Y)
   * @note Équivalent à getLocalScale().xy
   */
  virtual glm::vec2 getScale() const;

  /**
   * @brief Définit l'échelle de l'objet (2D, XY, Z reste inchangé)
   * @param scale Facteurs d'échelle (X, Y)
   * @note Équivalent à setLocalScale(vec3(scale, localScale_.z))
   */
  virtual void setScale(glm::vec2 scale);

  /**
   * @brief Callback appelé lorsque l'objet est sélectionné
   * @note Override optionnel pour ajouter une logique custom
   */
  virtual void onSelect() {}

  /**
   * @brief Callback appelé lorsque l'objet est désélectionné
   * @note Override optionnel pour ajouter une logique custom
   */
  virtual void onDeselect() {}

  /**
   * @brief Callback appelé avant la suppression de l'objet
   * @note Override optionnel pour nettoyage custom
   */
  virtual void onDelete() {}

  // ========== Propriétés communes ==========

  /**
   * @brief Obtient la visibilité de l'objet
   * @return true si visible
   */
  bool isVisible() const noexcept {
    return visible_;
  }

  /**
   * @brief Définit la visibilité de l'objet
   * @param visible true pour afficher, false pour masquer
   */
  void setVisible(bool visible) {
    visible_ = visible;
  }

  /**
   * @brief Obtient l'état de sélection de l'objet
   * @return true si sélectionné
   */
  bool isSelected() const noexcept {
    return selected_;
  }

  /**
   * @brief Définit l'état de sélection de l'objet
   * @param selected true pour sélectionner, false pour désélectionner
   * @note Déclenche onSelect() ou onDeselect() si l'état change
   */
  void setSelected(bool selected) {
    if (selected != selected_) {
      selected_ = selected;
      if (selected) {
        onSelect();
      } else {
        onDeselect();
      }
    }
  }

  // ========== Métadonnées de Type (pour UI/Introspection) ==========

  /**
   * @brief Obtient l'icône/label du type d'objet (pour affichage UI)
   * @return Chaîne descriptive du type (ex: "Rectangle", "Ellipse", "Camera")
   * @note Override dans les classes dérivées pour identifier le type
   */
  virtual std::string getTypeIcon() const {
    return "Object";
  }

  /**
   * @brief Obtient la couleur représentative du type (pour affichage UI)
   * @return Couleur associée au type (ex: bleu pour Rectangle, vert pour Ellipse)
   * @note Override dans les classes dérivées pour personnaliser la couleur
   */
  virtual ofColor getTypeColor() const {
    return ofColor::white;
  }

protected:
  // Note: name_ est hérité de SceneNode
  bool visible_ = true;   ///< Visibilité de l'objet
  bool selected_ = false; ///< État de sélection
};

} // namespace scene
