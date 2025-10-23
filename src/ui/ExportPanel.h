/**
 * @file ExportPanel.h
 * @brief Panel UI pour l'export de séquences d'images.
 */

#pragma once

#include "UIManager.h"
#include "ofxGui.h"
#include "render/SequenceExporter.h"

#include <functional>
#include <memory>

namespace ui {

/**
 * @class ExportPanel
 * @brief Interface utilisateur pour configurer et lancer l'export de séquences.
 * @details Affiche résolution, frame range, options MSAA/supersampling, progress bar.
 */
class ExportPanel : public UIPanel {
public:
  /**
   * @brief Constructeur.
   * @param x Position X du panel
   * @param y Position Y du panel
   */
  ExportPanel(float x, float y);

  /**
   * @brief Configure le panel (appelé par UIManager).
   */
  void setup() override;

  /**
   * @brief Affiche le panel (appelé par UIManager).
   */
  void draw() override;

  /**
   * @brief Définit le callback d'export.
   * @param cb Callback(SequenceSettings) appelé quand l'utilisateur clique "Export"
   */
  void setExportCallback(std::function<void(render::SequenceSettings)> cb);

  /**
   * @brief Met à jour la progress bar.
   * @param current Frame actuelle
   * @param total Nombre total de frames
   */
  void updateProgress(int current, int total);

  /**
   * @brief Réinitialise la progress bar (après export terminé/annulé).
   */
  void resetProgress();

  /**
   * @brief Indique si un export est en cours.
   * @param exporting true si en cours
   */
  void setExporting(bool exporting);

private:
  // --- Résolution ---
  ofxLabel resolutionLabel_;
  ofxButton preset720pBtn_;
  ofxButton preset1080pBtn_;
  ofxButton preset4kBtn_;
  ofParameter<int> widthParam_;
  ofParameter<int> heightParam_;

  // --- Mode ---
  ofxLabel modeLabel_;
  ofParameter<bool> liveModeParam_; ///< true = Live, false = Offline

  // --- Frame Range (Offline) / Duration (Live) ---
  ofxLabel frameRangeLabel_;
  ofParameter<int> startFrameParam_;
  ofParameter<int> endFrameParam_;
  ofParameter<float> recordingDurationParam_; ///< Durée en secondes (mode Live)
  ofParameter<int> fpsParam_;

  // --- Options ---
  ofxLabel optionsLabel_;
  ofParameter<int> msaaParam_;
  ofParameter<int> supersamplingParam_;
  ofParameter<bool> transparentBgParam_;

  // --- Export ---
  ofxButton exportBtn_;
  ofxButton cancelBtn_;
  ofxLabel progressLabel_;

  // --- État ---
  std::function<void(render::SequenceSettings)> exportCallback_;
  int currentFrame_ = 0;
  int totalFrames_ = 0;
  bool isExporting_ = false;
  bool ignoreFirstClickExport_ = true; // Bug ofxButton : ignore premier clic
  bool ignoreFirstClickCancel_ = true;
  bool ignoreFirstClick720p_ = true;
  bool ignoreFirstClick1080p_ = true;
  bool ignoreFirstClick4k_ = true;

  // --- Callbacks internes ---
  void onPreset720p();
  void onPreset1080p();
  void onPreset4k();
  void onExportClicked();
  void onCancelClicked();

  /**
   * @brief Génère SequenceSettings depuis les paramètres UI.
   * @return Configuration complète
   */
  render::SequenceSettings buildSettings() const;
};

} // namespace ui
