/**
 * @file SequenceExporter.h
 * @brief Export de séquences d'images (animation).
 */

#pragma once

#include "ImageExporter.h"

#include <functional>
#include <string>

namespace render {

/**
 * @enum ExportMode
 * @brief Mode d'export de séquence.
 */
enum class ExportMode {
  Offline, ///< Export offline : boucle sur frame range (bloque l'application)
  Live     ///< Export live : enregistre en temps réel pendant X secondes (permet interaction)
};

/**
 * @struct SequenceSettings
 * @brief Configuration pour l'export de séquences.
 * @details Hérite de ExportSettings (résolution, MSAA, etc.).
 */
struct SequenceSettings : ExportSettings {
  ExportMode mode = ExportMode::Offline; ///< Mode d'export (Offline/Live)
  int startFrame = 0;                    ///< Frame de début (mode Offline uniquement)
  int endFrame = 120;                    ///< Frame de fin incluse (mode Offline uniquement)
  float recordingDuration = 5.0f;        ///< Durée d'enregistrement en secondes (mode Live uniquement)
  int fps = 30;                          ///< Images par seconde
  std::string outputDir = "export/";     ///< Dossier de sortie
  std::string prefix = "frame_";         ///< Préfixe des fichiers (ex. "frame_")
  int padding = 4;                       ///< Nombre de zéros (ex. 4 = "0001", "0002")
};

/**
 * @class SequenceExporter
 * @brief Exporte une séquence d'images (animation).
 * @details Boucle sur les frames, appelle updateScene(frame), puis exporte chaque frame.
 */
class SequenceExporter {
public:
  /**
   * @brief Exporte une séquence d'images.
   * @param settings Configuration export
   * @param updateScene Lambda appelée avant chaque frame pour mettre à jour la scène
   * @param renderFunc Lambda qui dessine la scène
   * @return true si succès complet, false si annulé ou erreur
   * @pre settings.startFrame <= settings.endFrame
   * @post Fichiers créés dans outputDir si succès
   * @details Appelle progressCallback_ à chaque frame (si défini).
   */
  bool exportSequence(const SequenceSettings& settings,
                      std::function<void(int frame)> updateScene,
                      std::function<void()> renderFunc);

  /**
   * @brief Définit un callback de progression.
   * @param cb Callback(currentFrame, totalFrames)
   */
  void setProgressCallback(std::function<void(int, int)> cb);

  /**
   * @brief Annule l'export en cours.
   * @details Thread-safe (peut être appelé depuis un autre thread).
   */
  void cancel();

  /**
   * @brief Vérifie si un export est en cours.
   * @return true si exportSequence() est en cours d'exécution
   */
  bool isExporting() const {
    return isExporting_;
  }

  /**
   * @brief Met à jour l'enregistrement Live (appelé chaque frame depuis Application).
   * @param deltaTime Temps écoulé depuis la dernière frame (en secondes)
   * @param renderFunc Fonction de rendu de la scène
   * @details Ne fait rien si mode != Live ou si pas d'enregistrement en cours.
   */
  void updateLiveRecording(float deltaTime, std::function<void()> renderFunc);

private:
  ImageExporter imageExporter_;                    ///< Export de frames individuelles
  std::function<void(int, int)> progressCallback_; ///< Callback de progression
  bool cancelled_ = false;                         ///< Flag d'annulation
  bool isExporting_ = false;                       ///< Flag d'export en cours

  // --- État Live Recording ---
  SequenceSettings liveSettings_;        ///< Settings pour le mode Live
  std::function<void()> liveRenderFunc_; ///< Fonction de rendu (mode Live)
  float liveElapsedTime_ = 0.0f;         ///< Temps écoulé depuis début (secondes)
  float liveNextCaptureTime_ = 0.0f;     ///< Prochain temps de capture (secondes)
  int liveFrameCount_ = 0;               ///< Nombre de frames capturées (mode Live)

  /**
   * @brief Génère le nom de fichier pour une frame.
   * @param settings Configuration
   * @param frame Numéro de frame
   * @return Chemin complet (ex. "export/frame_0001.png")
   */
  std::string generateFilename(const SequenceSettings& settings, int frame) const;
};

} // namespace render
