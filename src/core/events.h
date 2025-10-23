/**
 * @file events.h
 * @brief Définitions des événements de l'application (structs C++)
 *
 * @details Tous les événements sont des structs simples passés via EventBus.
 * Organisation : Input (Early) → Scene (Late) → UI/Viewport (Late) → Système (Late)
 *
 * @note Certains événements (SelectionChanged, SceneModified, etc.) sont définis
 * mais pas encore utilisés (implémentation future, voir documentation de chaque struct).
 */

#pragma once

#include <cstdint>
#include <filesystem>
#include <glm/vec2.hpp>
#include <vector>

namespace core {

// ============================================================================
// TYPES FONDAMENTAUX
// ============================================================================

/**
 * @typedef NodeId
 * @brief Identifiant unique et stable d'un nœud de scène
 *
 * @details **Usage futur prévu :**
 * - Actuellement, le projet utilise des pointeurs `SceneObject*` pour identifier les objets.
 * - NodeId permettra un système de handles stables (les pointeurs peuvent être invalidés).
 * - Facilitera la sérialisation/désérialisation (sauvegarde de scène).
 * - Permettra un SceneGraph hiérarchique avec références parent/enfant persistantes.
 *
 * @note FUTURE : Pas encore implémenté. Migration prévue depuis SceneObject* vers NodeId.
 *
 * Exemple d'usage prévu :
 * @code
 * NodeId objId = sceneManager.addObject(...);
 * SceneObject* obj = sceneManager.getObject(objId);
 * eventBus.post(SelectionChanged{.now = {objId}});
 * @endcode
 */
using NodeId = std::uint32_t;

/**
 * @var kInvalidNodeId
 * @brief Valeur sentinelle pour NodeId invalide (équivalent de nullptr)
 */
constexpr NodeId kInvalidNodeId = static_cast<NodeId>(-1);

// ============================================================================
// ÉVÉNEMENTS D'INPUT (Phase EARLY)
// ============================================================================
// Posté par : InputManager::flush() → EventSystem::postEarly()
// Écouté par : Application, ToolManager, outils actifs (SelectTool, TranslateTool, etc.)

/**
 * @enum Action
 * @brief Actions utilisateur mappées depuis le clavier/souris
 *
 * @details Utilisé par InputManager pour traduire les touches/boutons en actions sémantiques.
 * Les outils (SelectTool, TranslateTool, RotateTool, ScaleTool) écoutent ces actions via EventBus.
 *
 * @note Mapping actuel (voir InputManager::processKeyboardInput) :
 * - PrimaryAction : clic gauche (sélection, manipulation)
 * - SecondaryAction : clic droit (menu contextuel, caméra)
 * - ActivateSelectTool : touche 'S'
 * - ActivateTranslateTool : touche 'W'
 * - ActivateRotateTool : touche 'E'
 * - ActivateScaleTool : touche 'R'
 * - Delete : touche Suppr ou Backspace
 * - Duplicate : Ctrl+D / Cmd+D (FUTURE)
 * - Undo : Ctrl+Z / Cmd+Z (FUTURE)
 * - Redo : Ctrl+Shift+Z / Cmd+Shift+Z ou Ctrl+Y / Cmd+Y (FUTURE)
 * - Focus : touche 'F' (FUTURE)
 * - ToggleGizmoSpace : touche 'X' (FUTURE: voir explication ci-dessous)
 *
 * **ToggleGizmoSpace** : Bascule entre espaces de référence du gizmo :
 * - **Local** : Axes du gizmo suivent l'orientation de l'objet (ex: axe Y=haut de l'objet)
 * - **World** : Axes du gizmo restent alignés sur les axes globaux (X→droite, Y→haut, Z→avant)
 * Utile pour manipuler des objets tournés de manière intuitive.
 */
enum class Action {
  PrimaryAction,          ///< Clic gauche (sélection, manipulation gizmo)
  SecondaryAction,        ///< Clic droit (menu contextuel, orbite caméra)
  ActivateSelectTool,     ///< Touche 'S' → activer l'outil de sélection
  ActivateTranslateTool,  ///< Touche 'W' → activer l'outil de translation
  ActivateRotateTool,     ///< Touche 'E' → activer l'outil de rotation
  ActivateScaleTool,      ///< Touche 'R' → activer l'outil d'échelle
  Delete,                 ///< Suppr/Backspace → supprimer sélection
  GroupSelectedObjects,   ///< Touche 'G' → grouper les objets sélectionnés
  UngroupSelectedObjects, ///< Touche 'Shift+G' → dégrouper le groupe sélectionné
  Duplicate,              ///< Ctrl+D / Cmd+D → dupliquer sélection (FUTURE: pas implémenté)
  Undo,                   ///< Ctrl+Z / Cmd+Z → annuler dernière action (FUTURE: pas implémenté)
  Redo,                   ///< Ctrl+Shift+Z ou Ctrl+Y → refaire dernière action (FUTURE: pas implémenté)
  Focus,                  ///< Touche 'F' → cadrer caméra sur sélection (FUTURE: pas implémenté)
  ToggleGizmoSpace        ///< Touche 'X' → basculer Local/Monde (FUTURE: pas implémenté, voir ci-dessous)
};

/**
 * @enum ButtonState
 * @brief État d'un bouton (souris/clavier)
 */
enum class ButtonState : std::uint8_t {
  Down,  ///< Bouton/touche pressé
  Up,    ///< Bouton/touche relâché
  Repeat ///< Touche maintenue (répétition clavier)
};

/**
 * @struct Modifiers
 * @brief Touches modificatrices (Shift/Ctrl/Alt/Super)
 *
 * @note Super = Cmd (macOS) ou Win (Windows)
 */
struct Modifiers {
  bool shift = false; ///< Touche Shift enfoncée
  bool ctrl = false;  ///< Touche Ctrl enfoncée
  bool alt = false;   ///< Touche Alt enfoncée
  bool super = false; ///< Touche Super/Cmd/Win enfoncée
};

/**
 * @struct InputAction
 * @brief Action utilisateur (ex: Delete, ActivateTranslateTool, Focus) avec modificateurs
 *
 * @details Posté par **InputManager::flush()** sur **EventSystem::earlyBus**
 * Écouté par **Application::handleInputAction()**, **ToolManager**
 *
 * Exemple d'usage :
 * @code
 * // Dans Application.cpp
 * eventSystem_.subscribe<core::InputAction>([this](const core::InputAction& action) {
 *   handleInputAction(action);
 * });
 * @endcode
 */
struct InputAction {
  Action action;     ///< Type d'action (Delete, Focus, etc.)
  ButtonState state; ///< État du bouton (Down/Up/Repeat)
  Modifiers mods;    ///< Modificateurs actifs (Shift/Ctrl/Alt/Super)
};

/**
 * @struct PointerInput
 * @brief Mouvement du pointeur (souris/trackpad)
 *
 * @details Posté par **InputManager::flush()** sur **EventSystem::earlyBus**
 * Écouté par **Application**, **ToolManager**, **outils actifs**
 *
 * @note Émis seulement si la souris a bougé depuis la frame précédente
 */
struct PointerInput {
  glm::vec2 pos;   ///< Position curseur (px fenêtre, 0,0 = coin haut-gauche)
  glm::vec2 delta; ///< Déplacement depuis la frame précédente (px)
};

/**
 * @struct ScrollInput
 * @brief Événement de scroll/molette
 *
 * @details Posté par **InputManager::flush()** sur **EventSystem::earlyBus**
 * Écouté par **CameraController** (future implémentation)
 *
 * @note Actuellement posté mais pas encore écouté (caméra contrôlée manuellement via ofEasyCam)
 */
struct ScrollInput {
  glm::vec2 delta{0.0f, 0.0f}; ///< x = horizontal, y = vertical (positif = haut/droite)
};

// ============================================================================
// ÉVÉNEMENTS DE SCÈNE (Phase LATE)
// ============================================================================
// Posté par : CommandStack (future), SceneManager, SelectionManager
// Écouté par : UI (mise à jour propriétés), Renderer (redraw), History (undo/redo)

/**
 * @struct SelectionChanged
 * @brief Notification de changement de sélection
 *
 * @details **Usage futur prévu :**
 * - Actuellement, SelectionManager appelle `notifySelectionChanged()` (vide).
 * - Objectif : découpler l'UI du SelectionManager via cet événement.
 * - L'UI (PropertiesPanel) écoutera cet événement pour mettre à jour les sliders.
 * - Le Renderer pourra redessiner les contours de sélection.
 *
 * @note FUTURE : Défini mais pas encore utilisé (TODO dans SelectionManager::notifySelectionChanged)
 *
 * Exemple d'usage prévu :
 * @code
 * // Dans SelectionManager.cpp
 * void SelectionManager::select(SceneObject* obj, bool additive) {
 *   // ... mise à jour de selected_
 *   eventSystem_.postLate(SelectionChanged{.prev = oldSelection, .now = selected_});
 * }
 *
 * // Dans PropertiesPanel.cpp
 * eventSystem_.subscribeLate<SelectionChanged>([this](const SelectionChanged& e) {
 *   updateProperties(e.now);
 * });
 * @endcode
 */
struct SelectionChanged {
  std::vector<NodeId> prev; ///< Sélection précédente (IDs des objets)
  std::vector<NodeId> now;  ///< Sélection actuelle (IDs des objets)
};

/**
 * @struct SceneModified
 * @brief Notification de modification de la scène
 *
 * @details **Usage futur prévu :**
 * - Objectif : notifier l'UI et le Renderer qu'un objet a changé.
 * - Permet d'invalider les caches (AABB, meshes), marquer la scène "dirty".
 * - Le Renderer pourra redessiner uniquement les objets modifiés (optimisation).
 * - L'historique (undo/redo) pourra sérialiser l'état avant/après.
 *
 * @note FUTURE : Défini mais pas encore utilisé
 *
 * Exemple d'usage prévu :
 * @code
 * // Dans TranslateTool.cpp (via Command)
 * void TranslateCommand::do() {
 *   object->setPosition3D(newPosition);
 *   eventSystem_.postLate(SceneModified{.kind = SceneModified::Kind::Transformed, .id = objectId});
 * }
 *
 * // Dans Renderer
 * eventSystem_.subscribeLate<SceneModified>([this](const SceneModified& e) {
 *   if (e.kind == SceneModified::Kind::Transformed) {
 *     invalidateCache(e.id);
 *   }
 * });
 * @endcode
 */
struct SceneModified {
  /**
   * @enum Kind
   * @brief Type de modification de scène
   */
  enum class Kind : std::uint8_t {
    NodeAdded,      ///< Nouvel objet ajouté à la scène
    NodeRemoved,    ///< Objet supprimé de la scène
    Transformed,    ///< Transform (position/rotation/scale) modifié
    MaterialChanged ///< Propriétés visuelles (couleur, matériau) modifiées
  } kind;
  NodeId id = kInvalidNodeId; ///< ID du nœud principalement concerné
};

// ============================================================================
// ÉVÉNEMENTS UI / VIEWPORT (Phase LATE)
// ============================================================================
// Posté par : Application::windowResized(), ViewportManager (futur)
// Écouté par : Renderer (ajustement projection), UI (repositionnement panneaux), Camera

/**
 * @struct ViewportResized
 * @brief Notification de redimensionnement du viewport
 *
 * @details **Usage futur prévu :**
 * - Actuellement, Application::windowResized() appelle directement des méthodes locales.
 * - Objectif : découpler les composants qui doivent réagir au redimensionnement.
 * - Les caméras pourront ajuster leur aspect ratio automatiquement.
 * - L'UI pourra repositionner les panneaux (dock system).
 * - Le Renderer pourra recréer les FBO à la nouvelle résolution.
 *
 * @note FUTURE : Défini mais pas encore utilisé (actuellement géré dans Application::windowResized)
 *
 * Exemple d'usage prévu :
 * @code
 * // Dans Application.cpp
 * void Application::windowResized(int w, int h) {
 *   eventSystem_.postLate(ViewportResized{.size = glm::ivec2(w, h)});
 * }
 *
 * // Dans Camera
 * eventSystem_.subscribeLate<ViewportResized>([this](const ViewportResized& e) {
 *   float aspect = e.size.x / (float)e.size.y;
 *   updateProjection(aspect);
 * });
 * @endcode
 */
struct ViewportResized {
  glm::ivec2 size; ///< Nouvelle largeur et hauteur (pixels)
};

// ============================================================================
// ÉVÉNEMENTS SYSTÈME (Phase LATE)
// ============================================================================
// Posté par : Application::dragEvent() (futur hook openFrameworks)
// Écouté par : SceneManager (import 3D), AssetManager (textures), UIManager

/**
 * @struct FileDropped
 * @brief Fichier glissé-déposé dans la fenêtre
 *
 * @details **Usage futur prévu :**
 * - Objectif : permettre l'import de fichiers par glisser-déposer.
 * - Types supportés prévus : .obj, .fbx, .dae (modèles 3D), .png, .jpg (textures).
 * - Le SceneManager importera automatiquement les fichiers 3D.
 * - L'AssetManager chargera les textures dans le cache.
 *
 * @note FUTURE : Défini mais pas encore utilisé (hook ofApp::dragEvent non encore implémenté)
 *
 * Exemple d'usage prévu :
 * @code
 * // Dans Application.cpp
 * void Application::dragEvent(ofDragInfo dragInfo) {
 *   for (const auto& file : dragInfo.files) {
 *     eventSystem_.postLate(FileDropped{.path = file});
 *   }
 * }
 *
 * // Dans SceneManager
 * eventSystem_.subscribeLate<FileDropped>([this](const FileDropped& e) {
 *   if (e.path.extension() == ".obj" || e.path.extension() == ".fbx") {
 *     importModel(e.path);
 *   }
 * });
 * @endcode
 */
struct FileDropped {
  std::filesystem::path path; ///< Chemin absolu du fichier glissé-déposé
};

} // namespace core
