/**
 * @file ResourceCache.h
 * @brief Cache global pour textures et modèles 3D
 */

#pragma once

#include "MeshData.h"
#include "Texture.h"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace render {

/**
 * @class ResourceCache
 * @brief Gestionnaire centralisé de ressources graphiques avec déduplication
 *
 * @details Responsabilités :
 * - **Cache de textures** : Évite de charger plusieurs fois le même fichier
 * - **Cache de modèles 3D** : Déduplication automatique des meshes
 * - **Déduplication automatique** : Même path = même shared_ptr
 * - **Gestion mémoire** : Libération automatique via shared_ptr
 * - **Listing pour UI** : getAllTextures()/getAllModels() pour affichage dans panels
 *
 * Architecture :
 * - Map interne : path (string) → texture/model (shared_ptr)
 * - Recherche en O(1) (unordered_map)
 * - Partage via shared_ptr (plusieurs objets → une ressource)
 *
 * Cas d'usage :
 * ```cpp
 * ResourceCache cache;
 *
 * // Textures
 * auto tex1 = cache.loadTexture("wood.png"); // CACHE MISS
 * auto tex2 = cache.loadTexture("wood.png"); // CACHE HIT
 *
 * // Modèles 3D
 * auto model1 = cache.loadModel("character.obj"); // CACHE MISS
 * auto model2 = cache.loadModel("character.obj"); // CACHE HIT
 * ```
 *
 * @note Thread-safety : NON (utiliser depuis le thread principal uniquement)
 * @note Évite les allocations dans la boucle de rendu (pré-charger les assets)
 */
class ResourceCache {
public:
  /**
   * @brief Constructeur par défaut
   */
  ResourceCache() = default;

  /**
   * @brief Charge ou récupère une texture depuis le cache
   * @param path Chemin vers fichier image (absolu ou relatif à data/)
   * @return Shared pointer vers texture (nullptr si échec de chargement)
   *
   * @post Si path existe en cache : retourne texture existante (CACHE HIT)
   * @post Si path absent du cache : charge nouveau fichier (CACHE MISS)
   * @post Si chargement échoue : retourne nullptr
   *
   * @details Cette méthode est **idempotente** : appeler plusieurs fois
   * avec le même path retourne toujours le même shared_ptr.
   *
   * @complexity O(1) amortized (recherche unordered_map)
   *
   * @note Pas d'allocations si texture déjà en cache (performance)
   */
  std::shared_ptr<Texture> loadTexture(const std::string& path);

  /**
   * @brief Récupère une texture déjà chargée
   * @param path Chemin vers fichier image
   * @return Shared pointer vers texture (nullptr si non trouvée)
   *
   * @details Contrairement à loadTexture(), cette méthode ne charge PAS
   * le fichier si absent. Utile pour vérifier si déjà en cache.
   *
   * @complexity O(1)
   */
  std::shared_ptr<Texture> getTexture(const std::string& path) const;

  /**
   * @brief Liste toutes les textures chargées
   * @return Vecteur de shared_ptr vers toutes les textures en cache
   *
   * @details Utile pour afficher la liste des assets dans l'UI.
   * L'ordre n'est pas garanti (unordered_map).
   *
   * @complexity O(n) avec n = nombre de textures
   */
  std::vector<std::shared_ptr<Texture>> getAllTextures() const;

  /**
   * @brief Obtient le nombre de textures en cache
   * @return Nombre de textures chargées
   *
   * @complexity O(1)
   */
  size_t getTextureCount() const {
    return textures_.size();
  }

  /**
   * @brief Teste si une texture est en cache
   * @param path Chemin vers fichier image
   * @return true si texture existe en cache, false sinon
   *
   * @complexity O(1)
   */
  bool hasTexture(const std::string& path) const;

  /**
   * @brief Vide complètement le cache
   * @post textures_ est vide, toutes les textures non référencées sont libérées
   *
   * @details Les textures encore référencées par des objets de la scène
   * restent valides (shared_ptr) mais ne sont plus dans le cache.
   *
   * @complexity O(n) avec n = nombre de textures
   */
  void clear();

  /**
   * @brief Retire une texture spécifique du cache
   * @param path Chemin vers fichier image
   * @return true si texture retirée, false si non trouvée
   *
   * @post La texture n'est plus dans le cache
   * @note Les objets qui référencent encore cette texture conservent leur shared_ptr
   *
   * @complexity O(1)
   */
  bool removeTexture(const std::string& path);

  // === Modèles 3D ===

  /**
   * @brief Charge ou récupère un modèle 3D depuis le cache
   * @param path Chemin vers fichier 3D (.obj, .fbx, .dae, etc.)
   * @return Shared pointer vers vecteur de MeshData (nullptr si échec)
   *
   * @post Si path existe en cache : retourne modèle existant (CACHE HIT)
   * @post Si path absent du cache : charge nouveau fichier (CACHE MISS)
   * @post Si chargement échoue : retourne nullptr
   *
   * @details Un modèle peut contenir plusieurs sous-meshes (ex: Cube + Sphere).
   * Le vecteur contient tous les meshes du fichier.
   *
   * @complexity O(1) amortized (recherche unordered_map)
   */
  std::shared_ptr<std::vector<MeshData>> loadModel(const std::string& path);

  /**
   * @brief Récupère un modèle déjà chargé
   * @param path Chemin vers fichier 3D
   * @return Shared pointer vers vecteur de MeshData (nullptr si non trouvé)
   *
   * @complexity O(1)
   */
  std::shared_ptr<std::vector<MeshData>> getModel(const std::string& path) const;

  /**
   * @brief Liste tous les modèles chargés
   * @return Vecteur de paires (path, meshes)
   *
   * @details Utile pour afficher la liste des modèles dans l'UI.
   * L'ordre n'est pas garanti (unordered_map).
   *
   * @complexity O(n) avec n = nombre de modèles
   */
  std::vector<std::pair<std::string, std::shared_ptr<std::vector<MeshData>>>> getAllModels() const;

  /**
   * @brief Obtient le nombre de modèles en cache
   * @return Nombre de modèles chargés
   *
   * @complexity O(1)
   */
  size_t getModelCount() const {
    return models_.size();
  }

  /**
   * @brief Teste si un modèle est en cache
   * @param path Chemin vers fichier 3D
   * @return true si modèle existe en cache, false sinon
   *
   * @complexity O(1)
   */
  bool hasModel(const std::string& path) const;

  /**
   * @brief Retire un modèle spécifique du cache
   * @param path Chemin vers fichier 3D
   * @return true si modèle retiré, false si non trouvé
   *
   * @post Le modèle n'est plus dans le cache
   * @note Les objets qui référencent encore ce modèle conservent leur shared_ptr
   *
   * @complexity O(1)
   */
  bool removeModel(const std::string& path);

  /**
   * @brief Ajoute une texture déjà créée au cache
   * @param key Clé sous laquelle stocker la texture (doit être unique)
   * @param texture Texture partagée à ajouter
   * @return true si ajoutée, false si la clé existe déjà
   *
   * @note Utile pour les textures générées procéduralement (pas de fichier)
   */
  bool addTexture(const std::string& key, std::shared_ptr<Texture> texture);

private:
  /**
   * @brief Map associant un chemin de fichier à une texture partagée
   *
   * @details Clé = chemin complet (string)
   * Valeur = shared_ptr vers Texture
   *
   * Invariant : Toutes les textures dans la map sont valides (isAllocated())
   */
  std::unordered_map<std::string, std::shared_ptr<Texture>> textures_;

  /**
   * @brief Map associant un chemin de fichier à un vecteur de meshes
   *
   * @details Clé = chemin complet (string)
   * Valeur = shared_ptr vers vector<MeshData>
   *
   * Invariant : Tous les modèles dans la map sont valides (non vides)
   */
  std::unordered_map<std::string, std::shared_ptr<std::vector<MeshData>>> models_;
};

} // namespace render
