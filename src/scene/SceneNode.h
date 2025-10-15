/**
 * @file SceneNode.h
 * @brief Node de base pour le graphe de scène hiérarchique
 * @date 2025-01-13
 */

#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <memory>
#include <string>
#include <vector>

namespace scene {

/**
 * @class SceneNode
 * @brief Node de base pour l'arbre de scène (Scene Graph)
 *
 * @details Implémente la hiérarchie parent/enfants avec transformations héritées.
 * Les transformations locales (relatives au parent) sont combinées pour obtenir
 * la transformation mondiale (absolue).
 *
 * Caractéristiques :
 * - Transform locale (position, rotation, scale) relative au parent
 * - Transform mondiale calculée paresseusement (dirty flag)
 * - Hiérarchie parent/enfants (arbre)
 * - Propagation de dirty flag aux enfants
 *
 * Ordre de composition des transformations : **T * R * S** (Translation, Rotation, Scale)
 *
 * @note Les méthodes de transform sont const-correct et thread-safe pour lecture
 * @note Les modifications de transform marquent automatiquement le node comme dirty
 */
class SceneNode {
public:
  /**
   * @brief Constructeur par défaut
   * @param name Nom du node (optionnel, pour debug/UI)
   */
  explicit SceneNode(const std::string& name = "Node");

  /**
   * @brief Destructeur virtuel
   * @note Détache automatiquement les enfants et le parent
   */
  virtual ~SceneNode();

  // ========== Hiérarchie ==========

  /**
   * @brief Ajoute un enfant au node
   * @param child Node enfant (propriété transférée, non nul)
   * @pre child != nullptr
   * @post child->getParent() == this
   * @post child est marqué dirty
   * @throws std::invalid_argument si child est nul ou déjà attaché à un parent
   */
  void addChild(std::unique_ptr<SceneNode> child);

  /**
   * @brief Retire un enfant du node
   * @param child Pointeur vers l'enfant à retirer
   * @return unique_ptr vers l'enfant retiré (nullptr si non trouvé)
   * @post child->getParent() == nullptr si trouvé
   */
  std::unique_ptr<SceneNode> removeChild(SceneNode* child);

  /**
   * @brief Obtient le parent du node
   * @return Pointeur vers le parent (nullptr si root)
   */
  SceneNode* getParent() const noexcept {
    return parent_;
  }

  /**
   * @brief Obtient les enfants du node
   * @return Référence const vers le vecteur d'enfants
   */
  const std::vector<std::unique_ptr<SceneNode>>& getChildren() const noexcept {
    return children_;
  }

  /**
   * @brief Teste si le node a des enfants
   * @return true si au moins un enfant existe
   */
  bool hasChildren() const noexcept {
    return !children_.empty();
  }

  /**
   * @brief Compte le nombre d'enfants directs
   * @return Nombre d'enfants (non récursif)
   */
  size_t getChildCount() const noexcept {
    return children_.size();
  }

  // ========== Transformations Locales (relatives au parent) ==========

  /**
   * @brief Définit la position locale
   * @param position Position relative au parent (ou absolue si root)
   * @post Node marqué dirty
   */
  void setLocalPosition(const glm::vec3& position);

  /**
   * @brief Obtient la position locale
   * @return Position relative au parent
   */
  glm::vec3 getLocalPosition() const noexcept {
    return localPosition_;
  }

  /**
   * @brief Définit la rotation locale (Euler angles XYZ)
   * @param rotation Rotation en radians (X, Y, Z)
   * @post Node marqué dirty
   * @note Ordre d'application : X → Y → Z
   */
  void setLocalRotation(const glm::vec3& rotation);

  /**
   * @brief Obtient la rotation locale
   * @return Rotation en radians (X, Y, Z)
   */
  glm::vec3 getLocalRotation() const noexcept {
    return localRotation_;
  }

  /**
   * @brief Définit l'échelle locale
   * @param scale Facteurs d'échelle (X, Y, Z)
   * @post Node marqué dirty
   * @note scale = (0, 0, 0) est valide (objet invisible)
   */
  void setLocalScale(const glm::vec3& scale);

  /**
   * @brief Obtient l'échelle locale
   * @return Facteurs d'échelle (X, Y, Z)
   */
  glm::vec3 getLocalScale() const noexcept {
    return localScale_;
  }

  // ========== Transformations Mondiales (absolues) ==========

  /**
   * @brief Calcule et retourne la matrice de transformation mondiale
   * @return Matrice 4x4 de transformation absolue
   * @note Calcul lazy (mis en cache, recalculé si dirty)
   * @complexity O(depth) dans l'arbre si dirty, O(1) sinon
   */
  const glm::mat4& getWorldTransform() const;

  /**
   * @brief Calcule la position mondiale
   * @return Position absolue dans l'espace monde
   * @note Utilise getWorldTransform() (lazy evaluation)
   */
  glm::vec3 getWorldPosition() const;

  /**
   * @brief Calcule la rotation mondiale (Euler angles)
   * @return Rotation absolue en radians (X, Y, Z)
   * @note Extrait depuis la matrice mondiale (peut perdre précision si gimbal lock)
   */
  glm::vec3 getWorldRotation() const;

  /**
   * @brief Calcule l'échelle mondiale
   * @return Facteurs d'échelle absolus (X, Y, Z)
   * @note Extrait depuis la matrice mondiale
   */
  glm::vec3 getWorldScale() const;

  // ========== Dirty Flag ==========

  /**
   * @brief Marque le node comme nécessitant un recalcul de transform
   * @post isDirty() == true
   * @post Tous les enfants sont marqués dirty (récursif)
   * @complexity O(n) avec n = nombre total de descendants
   */
  void markDirty();

  /**
   * @brief Teste si le node nécessite un recalcul
   * @return true si la transform mondiale doit être recalculée
   */
  bool isDirty() const noexcept {
    return isDirty_;
  }

  // ========== Métadonnées ==========

  /**
   * @brief Obtient le nom du node
   * @return Nom du node (pour debug/UI)
   */
  std::string getName() const noexcept {
    return name_;
  }

  /**
   * @brief Définit le nom du node
   * @param name Nouveau nom
   */
  void setName(const std::string& name) {
    name_ = name;
  }

protected:
  /**
   * @brief Calcule la matrice de transformation locale (T * R * S)
   * @return Matrice 4x4 de transformation locale
   * @note Appelé par getWorldTransform()
   */
  glm::mat4 computeLocalTransform() const;

  /**
   * @brief Détache ce node de son parent (appelé automatiquement par removeChild)
   * @post parent_ == nullptr
   */
  void detachFromParent();

  // ========== Membres protégés ==========

  std::string name_; ///< Nom du node (debug/UI)

  // Transform locale (relative au parent)
  glm::vec3 localPosition_ = glm::vec3(0.0f); ///< Position locale
  glm::vec3 localRotation_ = glm::vec3(0.0f); ///< Rotation locale (Euler XYZ en radians)
  glm::vec3 localScale_ = glm::vec3(1.0f);    ///< Échelle locale

  // Transform mondiale (calculée)
  mutable glm::mat4 worldTransform_ = glm::mat4(1.0f); ///< Matrice monde (cache)
  mutable bool isDirty_ = true;                        ///< Flag de recalcul

  // Hiérarchie
  SceneNode* parent_ = nullptr;                      ///< Pointeur vers parent (nullptr si root)
  std::vector<std::unique_ptr<SceneNode>> children_; ///< Liste des enfants (ownership)
};

} // namespace scene
