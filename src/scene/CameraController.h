/**
 * @file CameraController.h
 * @brief Contrôleur de caméra (orbit, pan, zoom) découplé
 *
 * @details Remplace les fonctionnalités de contrôle d'ofEasyCam en découplant
 * les transformations (Camera) et les contrôles interactifs (CameraController).
 *
 * Principe SRP : Sépare la gestion des inputs (Controller) de la représentation (Camera).
 */

#pragma once

#include "primitives/utils/Camera.h"

#include <glm/glm.hpp>

namespace scene {

/**
 * @class CameraController
 * @brief Contrôleur de caméra avec orbit/pan/zoom
 *
 * @details Gère les interactions souris pour contrôler une Camera.
 * Utilise un modèle orbit + distance + target (comme ofEasyCam).
 *
 * @note Ne stocke PAS de caméra (injection de dépendance)
 */
class CameraController {
public:
  /**
   * @brief Constructeur avec caméra optionnelle
   * @param camera Pointeur vers caméra à contrôler (peut être nullptr)
   */
  explicit CameraController(Camera* camera = nullptr);

  // Configuration
  void setCamera(Camera* camera) {
    camera_ = camera;
  }

  Camera* getCamera() const {
    return camera_;
  }

  /**
   * @brief Définit la cible autour de laquelle orbiter
   * @param target Position monde de la cible
   */
  void setTarget(const glm::vec3& target);

  /**
   * @brief Définit la distance de la caméra à la cible
   * @param distance Distance positive (clamped à [1, 10000])
   */
  void setDistance(float distance);

  /**
   * @brief Obtient la cible actuelle
   */
  glm::vec3 getTarget() const {
    return target_;
  }

  /**
   * @brief Obtient la distance actuelle
   */
  float getDistance() const {
    return distance_;
  }

  /**
   * @brief Synchronise le contrôleur depuis la position actuelle de la caméra
   * @details Recalcule azimuth_, elevation_, et distance_ depuis camera_->getPosition3D()
   *          Utile après un focusOnBounds() ou un setViewPreset() pour que les
   *          contrôles souris continuent à fonctionner correctement.
   * @pre camera_ != nullptr
   * @note Appeler après toute modification directe de la position de la caméra
   */
  void syncFromCamera();

  // Contrôles interactifs
  /**
   * @brief Orbite autour de la cible
   * @param deltaAzimuth Changement d'angle horizontal (radians)
   * @param deltaElevation Changement d'angle vertical (radians)
   */
  void orbit(float deltaAzimuth, float deltaElevation);

  /**
   * @brief Panne la caméra (déplace cible et caméra ensemble)
   * @param deltaX Déplacement horizontal (unités monde)
   * @param deltaY Déplacement vertical (unités monde)
   */
  void pan(float deltaX, float deltaY);

  /**
   * @brief Zoom (change distance)
   * @param deltaDistance Changement de distance (négatif = se rapprocher)
   */
  void zoom(float deltaDistance);

  /**
   * @brief Positionne la caméra selon une vue prédéfinie
   * @param view Type de vue (Top, Bottom, Front, Back, Left, Right)
   */
  enum class ViewPreset { Top, Bottom, Front, Back, Left, Right };
  void setViewPreset(ViewPreset view);

  // Mouse events (similaire à ofEasyCam)
  void enableMouseInput() {
    mouseEnabled_ = true;
  }

  void disableMouseInput() {
    mouseEnabled_ = false;
  }

  bool isMouseEnabled() const {
    return mouseEnabled_;
  }

  /**
   * @brief Vérifie si le pan est actuellement actif
   * @return true si le bouton milieu est pressé et le pan en cours
   */
  bool isPanning() const {
    return activeButton_ == 1; // Bouton milieu
  }

  /**
   * @brief Événement clic souris
   * @param x Position X écran
   * @param y Position Y écran
   * @param button Bouton (0=gauche, 1=milieu, 2=droite)
   * @param ctrlPressed Si Ctrl est maintenu
   * @param shiftPressed Si Shift est maintenu
   */
  void onMousePressed(int x, int y, int button, bool ctrlPressed = false, bool shiftPressed = false);

  /**
   * @brief Événement drag souris
   * @param x Position X écran
   * @param y Position Y écran
   * @param button Bouton maintenu
   * @param ctrlPressed Si Ctrl est maintenu
   * @param shiftPressed Si Shift est maintenu
   */
  void onMouseDragged(int x, int y, int button, bool ctrlPressed = false, bool shiftPressed = false);

  /**
   * @brief Événement molette
   * @param scroll Quantité de scroll (positif = vers le haut)
   */
  void onMouseScrolled(float scroll);

  /**
   * @brief Reset vers position par défaut
   */
  void reset();

private:
  Camera* camera_ = nullptr;

  // État orbital
  glm::vec3 target_{400, 300, 0}; // Centre de la scène par défaut
  float distance_ = 800.0f;
  float azimuth_ = 0.0f;   // Rotation horizontale (radians)
  float elevation_ = 0.3f; // Rotation verticale (radians), clampé à ±89°

  // État souris
  bool mouseEnabled_ = true;
  glm::vec2 lastMousePos_;
  int activeButton_ = -1; // -1 = aucun, 0/1/2 = bouton actif
  bool ctrlPressed_ = false;
  bool shiftPressed_ = false;

  // Sensibilités
  float orbitSensitivity_ = 0.005f;
  float panSensitivity_ = 1.0f;
  float zoomSensitivity_ = 50.0f;

  /**
   * @brief Met à jour la position de la caméra depuis les paramètres orbitaux
   * @post camera_->setPosition() et camera_->lookAt() appelés
   */
  void updateCameraFromOrbit();
};

} // namespace scene
