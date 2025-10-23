/**
 * @file SequenceExporter.cpp
 * @brief Implémentation de SequenceExporter.
 */

#include "SequenceExporter.h"

#include "ofLog.h"

#include <iomanip>
#include <sstream>

namespace render {

bool SequenceExporter::exportSequence(const SequenceSettings& settings,
                                      std::function<void(int frame)> updateScene,
                                      std::function<void()> renderFunc) {
  if (!renderFunc) {
    ofLogError("SequenceExporter") << "❌ renderFunc est null";
    return false;
  }

  // Reset flags
  cancelled_ = false;
  isExporting_ = true;

  // --- MODE LIVE : enregistrement en temps réel ---
  if (settings.mode == ExportMode::Live) {
    liveSettings_ = settings;
    liveRenderFunc_ = renderFunc;
    liveElapsedTime_ = 0.0f;
    liveNextCaptureTime_ = 0.0f;
    liveFrameCount_ = 0;

    int estimatedFrames = static_cast<int>(settings.recordingDuration * settings.fps);
    ofLogNotice("SequenceExporter") << "🎬 Début Live Recording: " << settings.recordingDuration << "s @ "
                                    << settings.fps << " fps (~" << estimatedFrames << " frames)";

    // Retourne immédiatement : l'enregistrement continue via updateLiveRecording()
    return true;
  }

  // --- MODE OFFLINE : export bloquant classique ---
  if (settings.startFrame > settings.endFrame) {
    ofLogError("SequenceExporter") << "❌ startFrame (" << settings.startFrame << ") > endFrame ("
                                   << settings.endFrame << ")";
    return false;
  }

  int totalFrames = settings.endFrame - settings.startFrame + 1;
  ofLogNotice("SequenceExporter") << "🎬 Début export séquence: " << totalFrames << " frames ("
                                  << settings.startFrame << " → " << settings.endFrame << ")";

  // Boucle sur les frames
  for (int frame = settings.startFrame; frame <= settings.endFrame; ++frame) {
    // Vérifier annulation
    if (cancelled_) {
      ofLogWarning("SequenceExporter") << "⚠️ Export annulé à la frame " << frame;
      isExporting_ = false;
      return false;
    }

    // 1. Mettre à jour la scène (animation)
    if (updateScene) {
      updateScene(frame);
    }

    // 2. Générer le nom de fichier
    std::string filename = generateFilename(settings, frame);

    // 3. Exporter la frame
    if (!imageExporter_.exportFrame(filename, settings, renderFunc)) {
      ofLogError("SequenceExporter") << "❌ Échec export frame " << frame;
      isExporting_ = false;
      return false;
    }

    // 4. Callback de progression
    if (progressCallback_) {
      int current = frame - settings.startFrame + 1;
      progressCallback_(current, totalFrames);
    }
  }

  isExporting_ = false;
  ofLogNotice("SequenceExporter") << "✅ Séquence exportée: " << totalFrames << " frames → "
                                  << settings.outputDir;
  return true;
}

void SequenceExporter::updateLiveRecording(float deltaTime, std::function<void()> renderFunc) {
  if (!isExporting_ || liveSettings_.mode != ExportMode::Live) {
    return; // Pas d'enregistrement Live en cours
  }

  liveElapsedTime_ += deltaTime;

  // Vérifier si la durée est atteinte
  if (liveElapsedTime_ >= liveSettings_.recordingDuration) {
    isExporting_ = false;
    ofLogNotice("SequenceExporter") << "✅ Live Recording terminé: " << liveFrameCount_
                                    << " frames capturées → " << liveSettings_.outputDir;
    return;
  }

  // Vérifier si on doit capturer une frame
  if (liveElapsedTime_ >= liveNextCaptureTime_) {
    // Capturer la frame actuelle
    std::string filename = generateFilename(liveSettings_, liveFrameCount_);

    if (imageExporter_.exportFrame(filename, liveSettings_, renderFunc)) {
      liveFrameCount_++;

      // Planifier la prochaine capture
      float interval = 1.0f / liveSettings_.fps;
      liveNextCaptureTime_ += interval;

      // Callback de progression
      if (progressCallback_) {
        int estimatedTotal = static_cast<int>(liveSettings_.recordingDuration * liveSettings_.fps);
        progressCallback_(liveFrameCount_, estimatedTotal);
      }
    } else {
      ofLogError("SequenceExporter") << "❌ Échec capture Live frame " << liveFrameCount_;
    }
  }

  // Vérifier annulation
  if (cancelled_) {
    isExporting_ = false;
    ofLogWarning("SequenceExporter") << "⚠️ Live Recording annulé (" << liveFrameCount_ << " frames)";
  }
}

void SequenceExporter::setProgressCallback(std::function<void(int, int)> cb) {
  progressCallback_ = cb;
}

void SequenceExporter::cancel() {
  cancelled_ = true;
  ofLogNotice("SequenceExporter") << "🛑 Demande d'annulation reçue";
}

std::string SequenceExporter::generateFilename(const SequenceSettings& settings, int frame) const {
  // Format: "export/frame_0001.png"
  std::ostringstream oss;
  oss << settings.outputDir << settings.prefix << std::setfill('0') << std::setw(settings.padding) << frame
      << "." << settings.format;
  return oss.str();
}

} // namespace render
