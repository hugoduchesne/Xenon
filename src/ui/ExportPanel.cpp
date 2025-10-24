/**
 * @file ExportPanel.cpp
 * @brief Implémentation de ExportPanel.
 */

#include "ExportPanel.h"

#include "ofLog.h"

namespace ui {

ExportPanel::ExportPanel(float x, float y) : UIPanel("Export", x, y, 300, 600) {}

void ExportPanel::setup() {
  guiPanel_.setup("📹 Export Sequence", "", bounds_.x, bounds_.y);

  // --- Resolution ---
  resolutionLabel_.setup("— Resolution —", "");
  guiPanel_.add(&resolutionLabel_);

  preset720pBtn_.setup("720p (1280x720)");
  preset720pBtn_.addListener(this, &ExportPanel::onPreset720p);
  guiPanel_.add(&preset720pBtn_);

  preset1080pBtn_.setup("1080p (1920x1080)");
  preset1080pBtn_.addListener(this, &ExportPanel::onPreset1080p);
  guiPanel_.add(&preset1080pBtn_);

  preset4kBtn_.setup("4K (3840x2160)");
  preset4kBtn_.addListener(this, &ExportPanel::onPreset4k);
  guiPanel_.add(&preset4kBtn_);

  widthParam_.set("Width", 1920, 320, 7680);
  guiPanel_.add(widthParam_);

  heightParam_.set("Height", 1080, 180, 4320);
  guiPanel_.add(heightParam_);

  // --- Mode ---
  modeLabel_.setup("— Mode —", "");
  guiPanel_.add(&modeLabel_);

  liveModeParam_.set("Live Recording", false);
  guiPanel_.add(liveModeParam_);

  // --- Frame Range (Offline) / Duration (Live) ---
  frameRangeLabel_.setup("— Parameters —", "");
  guiPanel_.add(&frameRangeLabel_);

  startFrameParam_.set("Start Frame", 0, 0, 10000);
  guiPanel_.add(startFrameParam_);

  endFrameParam_.set("End Frame", 120, 0, 10000);
  guiPanel_.add(endFrameParam_);

  recordingDurationParam_.set("Duration (sec)", 5.0f, 0.5f, 60.0f);
  guiPanel_.add(recordingDurationParam_);

  fpsParam_.set("FPS", 30, 1, 120);
  guiPanel_.add(fpsParam_);

  // --- Options ---
  optionsLabel_.setup("— Options —", "");
  guiPanel_.add(&optionsLabel_);

  msaaParam_.set("MSAA", 4, 0, 8);
  guiPanel_.add(msaaParam_);

  supersamplingParam_.set("Supersampling", 1, 1, 4);
  guiPanel_.add(supersamplingParam_);

  transparentBgParam_.set("Transparent Background", false);
  guiPanel_.add(transparentBgParam_);

  // --- Export Buttons ---
  exportBtn_.setup("🎬 Export Sequence");
  exportBtn_.addListener(this, &ExportPanel::onExportClicked);
  guiPanel_.add(&exportBtn_);

  cancelBtn_.setup("🛑 Cancel");
  cancelBtn_.addListener(this, &ExportPanel::onCancelClicked);
  guiPanel_.add(&cancelBtn_);

  progressLabel_.setup("Progress", "Ready");
  guiPanel_.add(&progressLabel_);

  ofLogNotice("ExportPanel") << "✅ Panel initialized";

  guiPanel_.minimize();
}

void ExportPanel::draw() {
  guiPanel_.draw();
}

void ExportPanel::setExportCallback(std::function<void(render::SequenceSettings)> cb) {
  exportCallback_ = cb;
}

void ExportPanel::updateProgress(int current, int total) {
  currentFrame_ = current;
  totalFrames_ = total;

  std::string progressText = "Frame " + std::to_string(current) + " / " + std::to_string(total) + " ("
                             + std::to_string(static_cast<int>((current * 100.0f) / total)) + "%)";
  progressLabel_.setup("Progress", progressText);
}

void ExportPanel::resetProgress() {
  currentFrame_ = 0;
  totalFrames_ = 0;
  progressLabel_.setup("Progress", "Ready");
}

void ExportPanel::setExporting(bool exporting) {
  isExporting_ = exporting;
}

void ExportPanel::onPreset720p() {
  if (ignoreFirstClick720p_) {
    ignoreFirstClick720p_ = false;
    return;
  }
  widthParam_ = 1280;
  heightParam_ = 720;
  ofLogNotice("ExportPanel") << "📐 Preset: 720p";
}

void ExportPanel::onPreset1080p() {
  if (ignoreFirstClick1080p_) {
    ignoreFirstClick1080p_ = false;
    return;
  }
  widthParam_ = 1920;
  heightParam_ = 1080;
  ofLogNotice("ExportPanel") << "📐 Preset: 1080p";
}

void ExportPanel::onPreset4k() {
  if (ignoreFirstClick4k_) {
    ignoreFirstClick4k_ = false;
    return;
  }
  widthParam_ = 3840;
  heightParam_ = 2160;
  ofLogNotice("ExportPanel") << "📐 Preset: 4K";
}

void ExportPanel::onExportClicked() {
  if (ignoreFirstClickExport_) {
    ignoreFirstClickExport_ = false;
    return;
  }

  if (isExporting_) {
    ofLogWarning("ExportPanel") << "⚠️ Export déjà en cours";
    return;
  }

  // Validation mode Offline
  if (!liveModeParam_ && startFrameParam_ > endFrameParam_) {
    ofLogError("ExportPanel") << "❌ Start Frame > End Frame";
    return;
  }

  if (!exportCallback_) {
    ofLogError("ExportPanel") << "❌ Aucun callback d'export défini";
    return;
  }

  render::SequenceSettings settings = buildSettings();
  if (liveModeParam_) {
    ofLogNotice("ExportPanel") << "🎬 Lancement Live Recording: " << settings.width << "x" << settings.height
                               << ", " << settings.recordingDuration << "s @ " << settings.fps << " fps";
  } else {
    ofLogNotice("ExportPanel") << "🎬 Lancement export: " << settings.width << "x" << settings.height << ", "
                               << (settings.endFrame - settings.startFrame + 1) << " frames";
  }

  exportCallback_(settings);
}

void ExportPanel::onCancelClicked() {
  if (ignoreFirstClickCancel_) {
    ignoreFirstClickCancel_ = false;
    return;
  }

  if (!isExporting_) {
    ofLogNotice("ExportPanel") << "ℹ️ Aucun export en cours";
    return;
  }

  ofLogNotice("ExportPanel") << "🛑 Annulation demandée (non implémentée ici, géré par Application)";
  // L'annulation est gérée par Application qui appelle sequenceExporter_.cancel()
}

render::SequenceSettings ExportPanel::buildSettings() const {
  render::SequenceSettings settings;
  settings.width = widthParam_;
  settings.height = heightParam_;
  settings.msaa = msaaParam_;
  settings.supersampling = supersamplingParam_;
  settings.transparentBg = transparentBgParam_;
  settings.fps = fpsParam_;
  settings.outputDir = "export/";
  settings.prefix = "frame_";
  settings.padding = 4;
  settings.format = transparentBgParam_ ? "png" : "png"; // Toujours PNG pour simplifier

  // Mode Offline ou Live
  if (liveModeParam_) {
    settings.mode = render::ExportMode::Live;
    settings.recordingDuration = recordingDurationParam_;
  } else {
    settings.mode = render::ExportMode::Offline;
    settings.startFrame = startFrameParam_;
    settings.endFrame = endFrameParam_;
  }

  return settings;
}

} // namespace ui
