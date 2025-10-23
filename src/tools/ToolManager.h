#pragma once

#include "CursorType.h"

#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <unordered_map>

// Forward declarations
class ofCamera;

namespace tools {
class Tool;
}

namespace core {
struct Modifiers;
}

namespace tools {

/**
 * @class ToolManager
 * @brief Gestionnaire d'outils (Select, Translate, Rotate, Scale)
 *
 * @details Responsabilités :
 * - Enregistrement et stockage des outils disponibles
 * - Activation/désactivation d'outil (appelle onActivate/onDeactivate)
 * - Forward des événements souris/clavier vers l'outil actif
 * - Gestion du curseur GLFW selon le type de Tool
 *
 * @note Utilise un cache pour les curseurs GLFW (évite recréation)
 */
class ToolManager {
public:
  ToolManager() = default;
  /**
   * @brief Destructeur - libère les curseurs GLFW (RAII)
   * @note Détruit automatiquement tous les curseurs cachés
   */
  ~ToolManager();

  /**
   * @brief Enregistre un nouvel outil
   * @param tool Propriété transférée (unique_ptr)
   * @pre tool != nullptr
   * @post L'outil est ajouté à tools_ avec son getName() comme clé
   */
  void registerTool(std::unique_ptr<Tool> tool);

  /**
   * @brief Active un outil par son nom
   * @param toolName Nom de l'outil (ex: "Select", "Translate")
   * @post L'ancien outil (si présent) reçoit onDeactivate(), le nouveau onActivate()
   * @note Met à jour le curseur GLFW selon Tool::getCursorType()
   */
  void setActiveTool(const std::string& toolName);

  /**
   * @brief Obtient l'outil actif
   * @return Pointeur raw vers Tool actif (nullptr si aucun)
   */
  Tool* getActiveTool() const {
    return activeTool_;
  }

  /**
   * @brief Obtient le nom de l'outil actif
   * @return Nom de l'outil (chaîne vide si aucun)
   */
  std::string getActiveToolName() const;

  /**
   * @brief Définit la caméra utilisée par les outils
   * @param camera Pointeur vers ofCamera (non-null)
   * @note Accepte ofCamera pour compatibilité avec scene::Camera
   * @post Tous les outils enregistrés reçoivent cette caméra
   */
  void setCamera(ofCamera* camera);

  /**
   * @brief Obtient la caméra externe
   * @return Pointeur vers ofCamera (peut être null)
   */
  ofCamera* getCamera() const {
    return camera_;
  }

  /**
   * @brief Obtient un outil par son nom
   * @param toolName Nom de l'outil
   * @return Pointeur raw vers Tool (nullptr si non trouvé)
   * @complexity O(1) lookup dans unordered_map
   */
  Tool* getTool(const std::string& toolName) const;

  // Forward des événements vers l'outil actif
  void onMouseDown(glm::vec2 screenPos, glm::vec2 worldPos, const core::Modifiers& mods);
  void onMouseMove(glm::vec2 worldPos, const core::Modifiers& mods);
  void onMouseUp(glm::vec2 worldPos, const core::Modifiers& mods);
  void onMouseDrag(glm::vec2 screenPos, glm::vec2 worldPos, glm::vec2 delta, const core::Modifiers& mods);

  void onKeyDown(int key, const core::Modifiers& mods);
  void onKeyUp(int key, const core::Modifiers& mods);

  // Mise à jour et rendu
  void update(float deltaTime);
  void draw();

private:
  // Helper methods (anciennement static globals - Lot H)
  void* getGLFWWindow() const;
  void setGLFWCursor(CursorType cursorType);

  std::unordered_map<std::string, std::unique_ptr<Tool>> tools_;
  Tool* activeTool_ = nullptr;
  ofCamera* camera_ = nullptr; // Changé de ofEasyCam* à ofCamera*

  // Cache de curseurs GLFW (anciennement static global - Lot H)
  /// @brief Cache pour éviter de recréer les curseurs GLFW à chaque activation
  std::unordered_map<int, void*> cursorCache_;
};

} // namespace tools
