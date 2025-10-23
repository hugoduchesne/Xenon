#pragma once

#include "CursorType.h"
#include "core/events.h"

#include <glm/glm.hpp>
#include <string>

// Forward declarations
class ofCamera;

namespace editor {
class History;
}

namespace scene {
class SceneManager;
}

namespace tools {

/**
 * @class Tool
 * @brief Classe abstraite pour tous les outils d'édition (Strategy Pattern)
 *
 * @details Définit l'interface commune pour les outils (Select, Translate, Rotate, Scale).
 * Chaque outil implémente son propre comportement pour les interactions utilisateur.
 *
 * Cycle de vie : onActivate() → onMouseXxx()/onKeyXxx() → update()/draw() → onDeactivate()
 *
 * @note Utilise le pattern Strategy pour encapsuler les comportements d'outil
 */
class Tool {
public:
  /**
   * @brief Construit un outil avec un nom
   * @param name Nom de l'outil (ex: "Select", "Translate")
   */
  explicit Tool(const std::string& name) : name_(name) {}

  virtual ~Tool() = default;

  /**
   * @brief Obtient le nom de l'outil
   * @return Nom de l'outil (invariant)
   */
  const std::string& getName() const {
    return name_;
  }

  /**
   * @brief Appelé lors de l'activation de l'outil
   * @note Override optionnel pour initialisation custom
   */
  virtual void onActivate() {}

  /**
   * @brief Appelé lors de la désactivation de l'outil
   * @note Override optionnel pour nettoyage custom
   */
  virtual void onDeactivate() {}

  /**
   * @brief Obtient le type de curseur GLFW pour cet outil
   * @return Type de curseur (CursorType::Arrow par défaut)
   * @note Utilisé par ToolManager pour changer le curseur
   */
  virtual CursorType getCursorType() const {
    return CursorType::Arrow; // Curseur par défaut
  }

  /**
   * @brief Appelé lors d'un clic souris
   * @param screenPos Position écran en pixels
   * @param worldPos Position monde projetée
   * @param mods Touches modificatrices (Shift/Ctrl/Alt)
   */
  virtual void onMouseDown(glm::vec2 screenPos, glm::vec2 worldPos, const core::Modifiers& mods) = 0;

  /**
   * @brief Appelé lors d'un mouvement souris
   * @param worldPos Position monde projetée
   * @param mods Touches modificatrices
   */
  virtual void onMouseMove(glm::vec2 worldPos, const core::Modifiers& mods) = 0;

  /**
   * @brief Appelé lors du relâchement d'un bouton souris
   * @param worldPos Position monde projetée
   * @param mods Touches modificatrices
   */
  virtual void onMouseUp(glm::vec2 worldPos, const core::Modifiers& mods) = 0;

  /**
   * @brief Appelé lors d'un drag souris (bouton maintenu)
   * @param screenPos Position écran en pixels
   * @param worldPos Position monde projetée
   * @param delta Déplacement depuis la dernière frame (monde)
   * @param mods Touches modificatrices
   */
  virtual void
  onMouseDrag(glm::vec2 screenPos, glm::vec2 worldPos, glm::vec2 delta, const core::Modifiers& mods) = 0;

  /**
   * @brief Appelé lors de l'appui sur une touche clavier
   * @param key Code touche (OF_KEY_*)
   * @param mods Touches modificatrices
   * @note Override optionnel
   */
  virtual void onKeyDown(int key, const core::Modifiers& mods) {}

  /**
   * @brief Appelé lors du relâchement d'une touche clavier
   * @param key Code touche (OF_KEY_*)
   * @param mods Touches modificatrices
   * @note Override optionnel
   */
  virtual void onKeyUp(int key, const core::Modifiers& mods) {}

  /**
   * @brief Mise à jour logique de l'outil
   * @param deltaTime Temps écoulé depuis la dernière frame (secondes)
   * @note Override optionnel, pas d'allocation mémoire
   */
  virtual void update(float deltaTime) {}

  /**
   * @brief Rendu visuel de l'outil (gizmos, overlays)
   * @note Override optionnel, appelé après camera_.begin()
   */
  virtual void draw() {}

  /**
   * @brief Test si l'outil est actuellement actif
   * @return true si l'outil est l'outil actif du ToolManager
   */
  bool isActive() const {
    return isActive_;
  }

  /**
   * @brief Définit la caméra utilisée pour la projection 3D→2D
   * @param camera Pointeur vers la caméra (peut être nullptr)
   * @note Appelé par Application lors de l'enregistrement du tool
   */
  void setCamera(const ofCamera* camera) {
    camera_ = camera;
  }

  /**
   * @brief Définit l'historique pour undo/redo
   * @param history Pointeur vers History (peut être nullptr)
   * @note Appelé par Application lors de l'enregistrement du tool
   */
  void setHistory(editor::History* history) {
    history_ = history;
  }

  /**
   * @brief Définit le gestionnaire de scène
   * @param sceneManager Pointeur vers SceneManager (peut être nullptr)
   * @note Appelé par Application lors de l'enregistrement du tool
   */
  void setSceneManager(scene::SceneManager* sceneManager) {
    sceneManager_ = sceneManager;
  }

protected:
  std::string name_;
  bool isActive_ = false;
  const ofCamera* camera_ = nullptr;            ///< Caméra pour projection 3D→2D (optionnel)
  editor::History* history_ = nullptr;          ///< Historique pour undo/redo (optionnel)
  scene::SceneManager* sceneManager_ = nullptr; ///< Gestionnaire de scène (pour TransformCommand)

  friend class ToolManager;
};

} // namespace tools
