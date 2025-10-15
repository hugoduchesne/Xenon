/**
 * @file ToolHelpers.h
 * @brief Fonctions utilitaires communes aux outils de manipulation (Translate, Rotate, Scale).
 * @date 2025-10-13
 *
 * @details
 * Ce module fournit des helpers réutilisables pour éviter la duplication de code
 * entre les différents outils de transformation.
 *
 * @defgroup tools_helpers Helpers d'Outils
 * @ingroup tools
 */

#pragma once

#include "ofColor.h"
#include "scene/SelectionManager.h"

#include <functional>
#include <glm/glm.hpp>


namespace tools {

/**
 * @brief Calcule le centre 3D de la sélection courante.
 *
 * @param selectionManager Le gestionnaire de sélection.
 * @return glm::vec3 Position moyenne des objets sélectionnés en espace monde.
 *                   Retourne (0, 0, 0) si aucun objet n'est sélectionné.
 *
 * @pre selectionManager doit être valide.
 * @post Le centre est calculé en moyennant les positions 3D de tous les objets.
 * @complexity O(n) où n = nombre d'objets sélectionnés.
 *
 * @note Si la sélection contient des objets non-3D, ils sont ignorés.
 *       Un fallback sur la bounding box 2D est utilisé si aucun objet 3D n'est trouvé.
 */
glm::vec3 getSelectionCenter3D(const scene::SelectionManager& selectionManager);

/**
 * @brief Dessine un gizmo avec gestion automatique du depth test.
 *
 * @param drawFunction Fonction de dessin du gizmo (lambda ou fonction).
 *
 * @details
 * Cette fonction encapsule la logique suivante :
 * - Désactive le depth test (gizmo toujours visible devant la géométrie).
 * - Appelle la fonction de dessin fournie.
 * - Réactive le depth test.
 *
 * @pre drawFunction ne doit pas être nullptr.
 * @post Le depth test est toujours réactivé, même en cas d'exception.
 *
 * @note Utilise ofPushStyle/ofPopStyle pour isoler l'état graphique.
 *
 * Exemple d'utilisation :
 * @code
 * drawGizmoWithDepthTest([&]() {
 *   gizmo_.drawTranslate(center, 50.0f);
 * });
 * @endcode
 */
void drawGizmoWithDepthTest(std::function<void()> drawFunction);

} // namespace tools
