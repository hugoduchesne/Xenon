#pragma once

namespace tools {

/**
 * @enum CursorType
 * @brief Types de curseurs disponibles pour les outils
 * @details Remplace les magic numbers par des types explicites (Lot G)
 */
enum class CursorType {
  Arrow,         ///< GLFW_ARROW_CURSOR - Curseur par défaut
  Hand,          ///< GLFW_HAND_CURSOR - Main (sélection)
  Move,          ///< GLFW_RESIZE_ALL_CURSOR - Déplacement (4 flèches)
  Crosshair,     ///< GLFW_CROSSHAIR_CURSOR - Croix (précision)
  ResizeDiagonal ///< GLFW_RESIZE_NWSE_CURSOR - Redimensionnement diagonal
};

} // namespace tools
