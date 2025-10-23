#include "InputManager.h"

#include "ofMain.h"

namespace core {

// ============================================================================
// HELPERS & MAPPINGS
// ============================================================================

Modifiers InputManager::readMods() {
  Modifiers m;
  m.shift = ofGetKeyPressed(OF_KEY_SHIFT);
  m.ctrl = ofGetKeyPressed(OF_KEY_CONTROL);
  m.alt = ofGetKeyPressed(OF_KEY_ALT);
#if defined(TARGET_OSX)
  m.super = ofGetKeyPressed(OF_KEY_COMMAND); // Cmd sur macOS
#else
  m.super = ofGetKeyPressed(OF_KEY_SUPER); // Win/Meta sur Windows/Linux
#endif
  return m;
}

// Helper : convertit bool → ButtonState
static inline ButtonState toButtonState(bool pressed) {
  return pressed ? ButtonState::Down : ButtonState::Up;
}

// Helper : vérifie Ctrl ou Cmd (multi-plateforme)
static inline bool isCtrlOrCmd(const Modifiers& mods) {
  return mods.ctrl || mods.super;
}

// ============================================================================
// RAW CALLBACKS (forwardés par ofApp)
// ============================================================================

void InputManager::onKey(int key, bool down) {
  keyQueue.push_back({key, down, readMods()});
}

void InputManager::onMouseButton(int button, bool down) {
  buttonQueue.push_back({button, down, readMods()});
}

void InputManager::onPointerMove(glm::vec2 pos) {
  currentPosition = pos;
  if (!hasPosition) {
    lastPosition = currentPosition;
    hasPosition = true;
  }
}

void InputManager::onPointerEnter(glm::vec2 pos) {
  hasPosition = true;
  lastPosition = currentPosition = pos;
}

void InputManager::onPointerExit(glm::vec2 /*pos*/) {
  hasPosition = false;
}

void InputManager::onScroll(float dy) {
  scrollAccumulation += dy; // sera émis au prochain flush()
}

// ============================================================================
// FLUSH (traitement différé des événements bufferisés)
// ============================================================================

void InputManager::flush(bool uiWantsMouse, bool uiWantsKeyboard) {
  processPointerInput(uiWantsMouse);
  processMouseButtons(uiWantsMouse);
  processKeyboardInput(uiWantsKeyboard);
  processScrollInput(uiWantsMouse);
}

// ============================================================================
// HELPERS DE TRAITEMENT (sous-fonctions de flush)
// ============================================================================

void InputManager::processPointerInput(bool uiWantsMouse) {
  if (!hasPosition) {
    return; // Pas de position valide
  }

  const glm::vec2 delta = currentPosition - lastPosition;
  const bool hasMoved = (delta.x != 0.0f || delta.y != 0.0f);

  if (!uiWantsMouse && hasMoved) {
    events.postEarly(PointerInput{currentPosition, delta});
  }

  lastPosition = currentPosition;
}

void InputManager::processMouseButtons(bool uiWantsMouse) {
  if (!uiWantsMouse) {
    for (const auto& b : buttonQueue) {
      if (b.button == OF_MOUSE_BUTTON_LEFT) {
        events.postEarly(InputAction{Action::PrimaryAction, toButtonState(b.down), b.mods});
        leftMouseButtonDown = b.down;
      } else if (b.button == OF_MOUSE_BUTTON_RIGHT) {
        events.postEarly(InputAction{Action::SecondaryAction, toButtonState(b.down), b.mods});
        rightMouseButtonDown = b.down;
      }
      // Note : Bouton milieu non utilisé actuellement (peut être ajouté au besoin)
    }
  }
  buttonQueue.clear();
}

void InputManager::processKeyboardInput(bool uiWantsKeyboard) {
  // IMPORTANT : Traiter les raccourcis globaux AVANT de laisser l'UI capturer le clavier
  // Ctrl+Z, Ctrl+Y, etc. doivent fonctionner même si l'UI a le focus

  if (uiWantsKeyboard) {
    // Traiter quand même les raccourcis globaux (Undo/Redo)
    for (const auto& k : keyQueue) {
      const int key = k.key;
      const bool down = k.down;
      const Modifiers& mods = k.mods;

      // Traiter SEULEMENT les raccourcis globaux avec Ctrl/Cmd
      // Note: Ctrl+Touche envoie des codes de contrôle ASCII (Ctrl+Z = 26, Ctrl+Y = 25, etc.)
      if (down && isCtrlOrCmd(mods)) {
        // Ctrl/Cmd + Z : Undo/Redo (code ASCII 26 = Ctrl+Z)
        if (key == 26) {
          const Action action = mods.shift ? Action::Redo : Action::Undo;
          events.postEarly(InputAction{action, ButtonState::Down, mods});
          keyQueue.clear();
          return;
        }

        // Ctrl/Cmd + Y : Redo (code ASCII 25 = Ctrl+Y)
        if (key == 25) {
          events.postEarly(InputAction{Action::Redo, ButtonState::Down, mods});
          keyQueue.clear();
          return;
        }
      }
    }

    // Autres touches : laisser l'UI les gérer
    keyQueue.clear();
    return;
  }

  for (const auto& k : keyQueue) {
    const int key = k.key;
    const bool down = k.down;
    const Modifiers& mods = k.mods;

    // ========== MAPPINGS SIMPLES (touche seule, keydown only) ====================
    // Outils : S/W/E/R
    if (down && !mods.ctrl && !mods.super) {
      Action action = Action::PrimaryAction; // valeur par défaut (sera écrasée)
      bool matched = true;

      switch (key) {
      case 's':
        action = Action::ActivateSelectTool;
        break;
      case 'w':
        action = Action::ActivateTranslateTool;
        break;
      case 'e':
        action = Action::ActivateRotateTool;
        break;
      case 'r':
        action = Action::ActivateScaleTool;
        break;
      case 'g':
      case 'G': // ✅ Shift+G envoie 'G' majuscule
        // Shift+G = Ungroup, G seul = Group
        if (mods.shift) {
          action = Action::UngroupSelectedObjects;
        } else {
          action = Action::GroupSelectedObjects;
        }
        break;
      case 'f':
        action = Action::Focus;
        break;
      case 'x':
        action = Action::ToggleGizmoSpace;
        break;
      default:
        matched = false;
        break;
      }

      if (matched) {
        events.postEarly(InputAction{action, ButtonState::Down, mods});
        continue; // Passer à la touche suivante
      }
    }

    // ========== MAPPINGS AVEC MODIFICATEURS (Ctrl/Cmd) ===========================
    // Note: Ctrl+Touche envoie des codes de contrôle ASCII (Ctrl+Z = 26, Ctrl+D = 4, etc.)
    if (down && isCtrlOrCmd(mods)) {
      // Ctrl/Cmd + D : Duplicate (code ASCII 4 = Ctrl+D)
      if (key == 4) {
        events.postEarly(InputAction{Action::Duplicate, ButtonState::Down, mods});
        continue;
      }

      // Ctrl/Cmd + Z : Undo/Redo (code ASCII 26 = Ctrl+Z)
      if (key == 26) {
        const Action action = mods.shift ? Action::Redo : Action::Undo;
        events.postEarly(InputAction{action, ButtonState::Down, mods});
        continue;
      }

      // Ctrl/Cmd + Y : Redo (code ASCII 25 = Ctrl+Y)
      if (key == 25) {
        events.postEarly(InputAction{Action::Redo, ButtonState::Down, mods});
        continue;
      }
    }

    // ========== TOUCHES SPÉCIALES =================================================
    // Delete / Backspace (keydown only)
    if (down && (key == OF_KEY_DEL || key == OF_KEY_BACKSPACE)) {
      events.postEarly(InputAction{Action::Delete, ButtonState::Down, mods});
      continue;
    }

    // Note : Ajoutez de nouveaux mappings ici si besoin
  }

  keyQueue.clear();
}

void InputManager::processScrollInput(bool uiWantsMouse) {
  const bool hasScroll = (scrollAccumulation != 0.0f);

  if (!uiWantsMouse && hasScroll) {
    events.postEarly(ScrollInput{glm::vec2(0.0f, scrollAccumulation)});
  }

  scrollAccumulation = 0.0f; // Remise à zéro systématique
}

} // namespace core
