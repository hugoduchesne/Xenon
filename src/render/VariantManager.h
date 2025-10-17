/**
 * @file VariantManager.h
 * @brief Gestionnaire de variants par type de mesh
 * @date 2025-01-17
 */

#pragma once

#include "Variant.h"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

// Forward declarations
namespace scene {
class Object3D;
class SceneManager;
} // namespace scene

namespace rendering {

/**
 * @class VariantManager
 * @brief Gestionnaire centralisé des variants visuels
 *
 * @details Responsable de :
 * - Enregistrer des variants par type d'objet (ex: "Sphere", "Cube")
 * - Récupérer la liste des variants disponibles pour un type
 * - Créer des instances d'objets avec un variant spécifique
 * - Appliquer un variant à un objet existant
 *
 * Architecture :
 * - Stocke une map `meshType → vector<Variant>`
 * - Permet de créer des variants personnalisés
 * - Fournit des variants par défaut pour les primitives standards
 *
 * @note Thread-safe : NON (à utiliser depuis le thread principal uniquement)
 */
class VariantManager {
public:
  VariantManager();

  /**
   * @brief Enregistre des variants pour un type de mesh
   * @param meshType Nom du type de mesh (ex: "Sphere", "Cube", "Rectangle")
   * @param variants Liste de variants disponibles pour ce type
   *
   * @post Les variants sont accessibles via getVariants(meshType)
   *
   * @details Si meshType existe déjà, les anciens variants sont remplacés.
   *
   * @complexity O(1) amortized
   */
  void registerVariants(const std::string& meshType, const std::vector<Variant>& variants);

  /**
   * @brief Ajoute un variant à un type de mesh existant
   * @param meshType Nom du type de mesh
   * @param variant Variant à ajouter
   *
   * @post Le variant est ajouté à la liste pour ce meshType
   *
   * @details Si meshType n'existe pas, il est créé avec ce variant.
   *
   * @complexity O(1) amortized
   */
  void addVariant(const std::string& meshType, const Variant& variant);

  /**
   * @brief Récupère les variants d'un type de mesh
   * @param meshType Nom du type de mesh
   * @return Référence constante vers le vecteur de variants
   *
   * @note Si meshType n'existe pas, retourne un vecteur vide
   *
   * @complexity O(1)
   */
  const std::vector<Variant>& getVariants(const std::string& meshType) const;

  /**
   * @brief Récupère un variant par nom
   * @param meshType Nom du type de mesh
   * @param variantName Nom du variant recherché
   * @return Pointeur vers le variant (nullptr si non trouvé)
   *
   * @complexity O(n) avec n = nombre de variants pour meshType
   */
  const Variant* getVariantByName(const std::string& meshType, const std::string& variantName) const;

  /**
   * @brief Récupère un variant par index
   * @param meshType Nom du type de mesh
   * @param index Index du variant (0-based)
   * @return Pointeur vers le variant (nullptr si index invalide)
   *
   * @complexity O(1)
   */
  const Variant* getVariantByIndex(const std::string& meshType, int index) const;

  /**
   * @brief Applique un variant à un objet existant
   * @param obj Pointeur vers l'objet à modifier
   * @param variant Variant à appliquer
   *
   * @pre obj != nullptr
   * @post L'objet a les propriétés visuelles du variant
   *
   * @complexity O(1)
   */
  void applyVariant(scene::Object3D* obj, const Variant& variant) const;

  /**
   * @brief Applique un variant par nom
   * @param obj Pointeur vers l'objet à modifier
   * @param meshType Type de mesh de l'objet
   * @param variantName Nom du variant à appliquer
   * @return true si le variant a été appliqué, false si non trouvé
   *
   * @pre obj != nullptr
   *
   * @complexity O(n) avec n = nombre de variants pour meshType
   */
  bool
  applyVariantByName(scene::Object3D* obj, const std::string& meshType, const std::string& variantName) const;

  /**
   * @brief Applique un variant par index
   * @param obj Pointeur vers l'objet à modifier
   * @param meshType Type de mesh de l'objet
   * @param index Index du variant (0-based)
   * @return true si le variant a été appliqué, false si index invalide
   *
   * @pre obj != nullptr
   *
   * @complexity O(1)
   */
  bool applyVariantByIndex(scene::Object3D* obj, const std::string& meshType, int index) const;

  /**
   * @brief Récupère tous les types de mesh enregistrés
   * @return Vecteur contenant tous les noms de types de mesh
   *
   * @complexity O(n) avec n = nombre de types de mesh
   */
  std::vector<std::string> getAllMeshTypes() const;

  /**
   * @brief Vide tous les variants enregistrés
   * @post variants_ est vide
   *
   * @complexity O(n) avec n = nombre total de variants
   */
  void clear();

private:
  /**
   * @brief Map associant un type de mesh à ses variants
   *
   * @details Clé = nom du type de mesh (ex: "Sphere")
   * Valeur = vecteur de variants disponibles pour ce type
   */
  std::unordered_map<std::string, std::vector<Variant>> variants_;

  /**
   * @brief Vecteur vide retourné quand un meshType n'existe pas
   */
  static const std::vector<Variant> emptyVariants_;

  /**
   * @brief Initialise les variants par défaut pour les primitives
   *
   * @details Enregistre automatiquement :
   * - "Sphere" → tous les presets
   * - "Cube" → tous les presets
   * - "Rectangle" → tous les presets
   * - "Ellipse" → tous les presets
   * - "Polygon" → tous les presets
   * - "Star" → tous les presets
   * - "Triangle" → tous les presets
   * - "Line" → variants adaptés (Wireframe, Neon)
   *
   * @post variants_ contient tous les variants par défaut
   */
  void initializeDefaultVariants();
};

} // namespace rendering
