/**
 * @file CameraManager.h
 * @brief Gestionnaire de 4 caméras prédéfinies
 * @date 2025-01-13
 *
 * @details Gère 4 caméras (Perspective, Top, Front, Right) et leurs contrôleurs.
 * Remplace ofEasyCam dans l'architecture de Xenon.
 *
 * Pattern Manager : Responsable du cycle de vie et de l'accès aux caméras.
 */

#pragma once

#include "CameraController.h"
#include "primitives/utils/Camera.h"

#include <array>
#include <memory>
#include <string>

namespace scene {

/**
 * @class CameraManager
 * @brief Gestionnaire de 4 caméras avec contrôles
 *
 * @details Caméras prédéfinies :
 * - Index 0 : Perspective (vue libre)
 * - Index 1 : Top (vue de dessus, orthographique)
 * - Index 2 : Front (vue de face, orthographique)
 * - Index 3 : Right (vue de droite, orthographique)
 *
 * Chaque caméra a son propre CameraController.
 */
class CameraManager {
public:
  CameraManager();

  /**
   * @brief Obtient la caméra active
   * @return Pointeur non-null vers caméra active
   */
  Camera* getActiveCamera() {
    return cameras_[activeIndex_].get();
  }

  const Camera* getActiveCamera() const {
    return cameras_[activeIndex_].get();
  }

  /**
   * @brief Cast en ofCamera* pour compatibilité avec API OpenFrameworks
   * @return Pointeur ofCamera (base class de Camera)
   * @note Utilise cast static car Camera hérite de ofCamera
   */
  ofCamera* getActiveCameraAsOF() {
    return static_cast<ofCamera*>(cameras_[activeIndex_].get());
  }

  const ofCamera* getActiveCameraAsOF() const {
    return static_cast<const ofCamera*>(cameras_[activeIndex_].get());
  }

  /**
   * @brief Obtient une caméra par index
   * @param index 0=Persp, 1=Top, 2=Front, 3=Right
   * @pre index >= 0 && index < 4
   * @return Pointeur non-null vers caméra
   */
  Camera* getCamera(int index);

  const Camera* getCamera(int index) const;

  /**
   * @brief Définit la caméra active
   * @param index Index (0-3)
   * @pre index >= 0 && index < 4
   */
  void setActiveCamera(int index);

  /**
   * @brief Index de la caméra active
   * @return Index entre 0 et 3
   */
  int getActiveCameraIndex() const {
    return activeIndex_;
  }

  /**
   * @brief Nombre total de caméras
   * @return 4 (toujours)
   */
  size_t getCameraCount() const {
    return cameras_.size();
  }

  /**
   * @brief Tableau complet des caméras (lecture seule)
   */
  const std::array<std::unique_ptr<Camera>, 4>& getAllCameras() const {
    return cameras_;
  }

  /**
   * @brief Obtient le contrôleur de la caméra active
   * @return Pointeur non-null vers contrôleur actif
   */
  CameraController* getActiveController() {
    return &controllers_[activeIndex_];
  }

  const CameraController* getActiveController() const {
    return &controllers_[activeIndex_];
  }

  /**
   * @brief Obtient un contrôleur par index
   * @param index Index de caméra (0-3)
   * @return Pointeur non-null vers contrôleur
   */
  CameraController* getController(int index);

  /**
   * @brief Setup vues orthographiques (Top/Front/Right)
   * @details Configure position, orientation et orthoSize des caméras ortho
   */
  void setupOrthoViews();

  /**
   * @brief Mise à jour (synchronisation caméras)
   * @param deltaTime Temps écoulé (secondes)
   */
  void update(float deltaTime);

  // ========== Événements souris (délègue au contrôleur actif) ==========

  /**
   * @brief Événement clic souris
   * @note Délègue au contrôleur de la caméra active
   */
  void onMousePressed(int x, int y, int button, bool ctrlPressed = false, bool shiftPressed = false) {
    getActiveController()->onMousePressed(x, y, button, ctrlPressed, shiftPressed);
  }

  /**
   * @brief Événement drag souris
   */
  void onMouseDragged(int x, int y, int button, bool ctrlPressed = false, bool shiftPressed = false) {
    getActiveController()->onMouseDragged(x, y, button, ctrlPressed, shiftPressed);
  }

  /**
   * @brief Événement molette
   */
  void onMouseScrolled(float scroll) {
    getActiveController()->onMouseScrolled(scroll);
  }

  /**
   * @brief Active/désactive les contrôles souris
   */
  void enableMouseInput() {
    getActiveController()->enableMouseInput();
  }

  void disableMouseInput() {
    getActiveController()->disableMouseInput();
  }

  bool isMouseEnabled() const {
    return getActiveController()->isMouseEnabled();
  }

private:
  std::array<std::unique_ptr<Camera>, 4> cameras_;
  std::array<CameraController, 4> controllers_; // Un par caméra
  int activeIndex_ = 0;

  void initializeCameras();
};

} // namespace scene
