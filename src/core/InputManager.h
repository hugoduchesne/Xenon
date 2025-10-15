/**
 * @file InputManager.h
 * @brief Gestionnaire d'entrées utilisateur (clavier, souris, manette)
 * @date 2025-01-12
 */

#pragma once
#include "core/EventSystem.h"
#include "core/events.h"

#include <glm/vec2.hpp>

namespace core {

/**
 * @class InputManager
 * @brief Gestionnaire centralisé des entrées utilisateur
 *
 * @details Reçoit les événements bruts de l'application (OF) et les transforme
 * en événements typés (InputAction, PointerInput, ScrollInput) publiés sur EventSystem.
 *
 * Flux : ofApp → InputManager::onXxx() → buffer → flush() → EventSystem::postEarly()
 *
 * @note Appeler flush() chaque frame depuis update()
 */
class InputManager {
public:
  /**
   * @brief Construit l'InputManager avec référence au système d'événements
   * @param es Référence au EventSystem (doit survivre au InputManager)
   */
  explicit InputManager(EventSystem& es) : events(es) {}

  /**
   * @brief Callback touche clavier (forwardé par ofApp)
   * @param key Code de la touche (OF_KEY_*)
   * @param down true si appuyée, false si relâchée
   */
  void onKey(int key, bool down);

  /**
   * @brief Callback bouton souris (forwardé par ofApp)
   * @param button Bouton souris (OF_MOUSE_BUTTON_*)
   * @param down true si appuyé, false si relâché
   */
  void onMouseButton(int button, bool down);

  /**
   * @brief Callback mouvement pointeur (forwardé par ofApp)
   * @param pos Position écran en pixels (0,0 = coin haut-gauche)
   */
  void onPointerMove(glm::vec2 pos);

  /**
   * @brief Callback entrée pointeur dans la fenêtre
   * @param pos Position écran en pixels
   */
  void onPointerEnter(glm::vec2 pos);

  /**
   * @brief Callback sortie pointeur de la fenêtre
   * @param pos Position écran en pixels
   */
  void onPointerExit(glm::vec2 pos);

  /**
   * @brief Callback scroll/molette (forwardé par ofApp)
   * @param dy Delta vertical (positif = scroll haut)
   */
  void onScroll(float dy);

  /**
   * @brief Traite les entrées bufferisées et publie les événements
   * @param uiWantsMouse true si l'UI capture la souris (pas d'événements envoyés)
   * @param uiWantsKeyboard true si l'UI capture le clavier (pas d'événements envoyés)
   * @post Tous les buffers sont vidés, événements publiés sur EventSystem::earlyBus()
   * @note À appeler une fois par frame depuis update()
   */
  void flush(bool uiWantsMouse, bool uiWantsKeyboard);

  /**
   * @brief Obtient la position actuelle du pointeur
   * @return Position écran en pixels (coordonnées OF)
   */
  glm::vec2 getCurrentPosition() const {
    return currentPosition;
  }

private:
  EventSystem& events;

  // états & buffers
  glm::vec2 lastPosition{0}, currentPosition{0};
  bool hasPosition = false;
  float scrollAccumulation = 0.0f;
  bool leftMouseButtonDown = false, rightMouseButtonDown = false, spaceDown = false;

  struct PendingButton {
    int button;
    bool down;
    Modifiers mods;
  };

  struct PendingKey {
    int key;
    bool down;
    Modifiers mods;
  };

  std::vector<PendingButton> buttonQueue;
  std::vector<PendingKey> keyQueue;

  /**
   * @brief Traite le mouvement du pointeur et publie PointerInput si changement
   * @param uiWantsMouse true si l'UI capture la souris (pas d'événements envoyés)
   * @post Si hasPosition && delta != 0 && !uiWantsMouse : poste PointerInput(pos, delta)
   * @note Appelé par flush()
   */
  void processPointerInput(bool uiWantsMouse);

  /**
   * @brief Traite la file des boutons souris et publie InputAction (PrimaryAction/SecondaryAction)
   * @param uiWantsMouse true si l'UI capture la souris (pas d'événements envoyés)
   * @post buttonQueue vidée, événements postés si !uiWantsMouse
   * @note Mapping : clic gauche → PrimaryAction, clic droit → SecondaryAction
   * @note Appelé par flush()
   */
  void processMouseButtons(bool uiWantsMouse);

  /**
   * @brief Traite la file des touches clavier et publie InputAction (Delete, ActivateSelectTool, etc.)
   * @param uiWantsKeyboard true si l'UI capture le clavier (pas d'événements envoyés)
   * @post keyQueue vidée, événements postés si !uiWantsKeyboard
   * @note Mapping : S→ActivateSelectTool, W→ActivateTranslateTool, E→ActivateRotateTool, R→ActivateScaleTool,
   *       Suppr/Backspace→Delete, Ctrl+D→Duplicate, Ctrl+Z→Undo, Ctrl+Y/Ctrl+Shift+Z→Redo, F→Focus,
   * X→ToggleGizmoSpace
   * @note Appelé par flush()
   */
  void processKeyboardInput(bool uiWantsKeyboard);

  /**
   * @brief Traite l'accumulation de scroll et publie ScrollInput si non-zéro
   * @param uiWantsMouse true si l'UI capture la souris (pas d'événements envoyés)
   * @post scrollAccumulation remis à 0, événement posté si != 0 && !uiWantsMouse
   * @note Appelé par flush()
   */
  void processScrollInput(bool uiWantsMouse);

  /**
   * @brief Lit l'état actuel des modificateurs (Shift/Ctrl/Alt/Super)
   * @return Struct Modifiers avec les flags
   * @note Appelle ofGetKeyPressed() pour lecture immédiate
   * @note Méthode static, peut être appelée sans instance InputManager
   */
  static Modifiers readMods();
};

} // namespace core