/**
 * @file SceneManager.h
 * @brief Gestionnaire central de la scène 3D/2D
 * @date 2025-01-12
 */

#pragma once

#include "Camera.h"
#include "Light.h"
#include "Object3D.h"
#include "SceneObject.h"
#include "ofMain.h"

#include <memory>
#include <unordered_map>
#include <vector>

namespace scene {

/**
 * @class SceneManager
 * @brief Gestionnaire de scène : collection d'objets, caméra, lumières, sélection
 *
 * @details Responsabilités :
 * - Gestion du cycle de vie des SceneObject (add/remove/clear)
 * - Picking 2D/3D (ray-casting via caméra)
 * - Update/Draw de tous les objets visibles
 * - Sélection unique (index-based, sera remplacé par SelectionManager à terme)
 * - Gestion de caméra et lumières
 *
 * @note La sélection via selectedIndex_ est dépréciée, préférer SelectionManager
 */
class SceneManager {
public:
  SceneManager() = default;
  ~SceneManager() = default;

  /**
   * @brief Définit la caméra externe
   * @param camera Pointeur vers ofCamera (non-null)
   * @note SceneManager ne possède pas la caméra
   * @note Accepte ofCamera (base class) pour compatibilité avec scene::Camera
   */
  void setCamera(ofCamera* camera) {
    camera_ = camera;
  }

  /**
   * @brief Obtient la caméra externe
   * @return Pointeur vers ofCamera (peut être null)
   */
  ofCamera* getCamera() const {
    return camera_;
  }

  /**
   * @brief Crée et ajoute un objet de type T à la scène
   * @tparam T Type d'objet dérivé de SceneObject
   * @tparam Args Types des arguments du constructeur
   * @param args Arguments à forwarder au constructeur de T
   * @return Pointeur raw vers l'objet créé (propriété conservée par SceneManager)
   */
  template <typename T, typename... Args> T* addObject(Args&&... args);

  /**
   * @brief Ajoute un objet existant à la scène
   * @param object Propriété transférée (unique_ptr)
   * @return Pointeur raw vers l'objet ajouté (non-owning)
   * @pre object != nullptr
   * @post SceneManager possède l'objet
   * @note Utile avec PrimitiveFactory
   */
  SceneObject* addObject(std::unique_ptr<SceneObject> object);

  /**
   * @brief Supprime un objet par index
   * @param index Index dans le vecteur objects_
   * @pre index >= 0 && index < objects_.size()
   * @post L'objet est détruit, selectedIndex_ mis à jour
   */
  void removeObject(int index);

  /**
   * @brief Supprime un objet par pointeur
   * @param object Pointeur vers l'objet à supprimer
   * @complexity O(n) avec n = nombre d'objets
   */
  void removeObject(SceneObject* object);

  /**
   * @brief Retire un objet et retourne son ownership
   * @param obj Pointeur vers objet à retirer
   * @return unique_ptr vers objet (nullptr si non trouvé)
   * @post L'objet n'est plus dans objects_
   * @note Utile pour déplacer un objet vers un groupe sans le détruire
   */
  std::unique_ptr<SceneObject> extractObject(SceneObject* obj);

  /**
   * @brief Supprime tous les objets de la scène
   * @post objects_.empty() == true, selectedIndex_ == -1
   */
  void clearObjects();

  /**
   * @brief Sélectionne un objet par index
   * @param index Index dans objects_ (-1 pour désélectionner)
   * @note API dépréciée, préférer SelectionManager
   */
  void setSelected(int index);

  /**
   * @brief Sélectionne un objet par pointeur
   * @param object Pointeur vers l'objet à sélectionner
   * @complexity O(n) recherche linéaire
   */
  void setSelected(SceneObject* object);

  /**
   * @brief Désélectionne l'objet actuel
   * @post selectedIndex_ == -1
   */
  void clearSelection();

  /**
   * @brief Obtient l'index de l'objet sélectionné
   * @return Index (-1 si aucune sélection)
   */
  int getSelectedIndex() const {
    return selectedIndex_;
  }

  /**
   * @brief Test si un objet est sélectionné
   * @return true si selectedIndex_ >= 0
   */
  bool hasSelection() const {
    return selectedIndex_ >= 0;
  }

  /**
   * @brief Obtient l'objet sélectionné
   * @return Pointeur raw (nullptr si aucune sélection)
   */
  SceneObject* getSelectedObject();

  /**
   * @brief Obtient l'objet sélectionné (const)
   * @return Pointeur raw const (nullptr si aucune sélection)
   */
  const SceneObject* getSelectedObject() const;

  // Accès aux objets
  std::vector<std::unique_ptr<SceneObject>>& getObjects() {
    return objects_;
  }

  const std::vector<std::unique_ptr<SceneObject>>& getObjects() const {
    return objects_;
  }

  // Filtrage par type
  template <typename T> std::vector<T*> getObjectsOfType() const;

  // Picking
  int pickObject(glm::vec2 worldPoint) const;
  int pickObject3D(glm::vec2 screenPoint) const; // Utilise camera_ (deprecated pour multi-view)

  /**
   * @brief Picking 3D avec caméra spécifique (pour multi-view)
   * @param screenPoint Position écran (pixels, relatif à la fenêtre)
   * @param camera Caméra à utiliser pour le ray casting
   * @param viewport Rectangle du viewport (pour conversion screenToWorld correcte)
   * @return Index de l'objet (-1 si aucun)
   */
  int pickObject3D(glm::vec2 screenPoint, const ofCamera& camera, const ofRectangle& viewport) const;

  // Mise à jour et rendu
  void update(float deltaTime);
  void draw();

  // Gestion des caméras
  Camera* getActiveCamera() const {
    return activeCamera_;
  }

  void setActiveCamera(Camera* camera) {
    activeCamera_ = camera;
  }

  void setActiveCamera(int index);

  // Gestion de la vue/navigation
  glm::vec2 getCameraOffset() const {
    return cameraOffset_;
  }

  void setCameraOffset(const glm::vec2& offset) {
    cameraOffset_ = offset;
  }

  void resetCameraOffset() {
    cameraOffset_ = glm::vec2(0, 0);
  }

  // Gestion des lumières
  std::vector<Light*> getLights() const;

  void enableLighting(bool enable) {
    lightingEnabled_ = enable;
  }

  bool isLightingEnabled() const {
    return lightingEnabled_;
  }

  // Demo
  void createDemoScene();

private:
  std::vector<std::unique_ptr<SceneObject>> objects_;
  int selectedIndex_ = -1;

  // Caméra active
  Camera* activeCamera_ = nullptr;
  ofCamera* camera_ = nullptr; // Caméra externe (ofCamera au lieu de ofEasyCam)

  // Offset de la vue (pour navigation infinie)
  glm::vec2 cameraOffset_ = glm::vec2(0, 0);

  // Éclairage
  bool lightingEnabled_ = false;

  // Méthodes utilitaires
  void updateObjectIndices();
  void setupLighting();
};

// Implémentation des templates
template <typename T, typename... Args> T* SceneManager::addObject(Args&&... args) {
  auto object = std::make_unique<T>(std::forward<Args>(args)...);
  T* ptr = object.get();
  objects_.push_back(std::move(object));
  return ptr;
}

template <typename T> std::vector<T*> SceneManager::getObjectsOfType() const {
  std::vector<T*> result;
  for (const auto& obj : objects_) {
    if (auto* casted = dynamic_cast<T*>(obj.get())) {
      result.push_back(casted);
    }
  }
  return result;
}

} // namespace scene
