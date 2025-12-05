/**
 * @file AssetPanel.cpp
 * @brief Implémentation du panel Assets
 * @date 2025-01-17
 */

#include "AssetPanel.h"

#include "ofFileUtils.h"
#include "ofGraphics.h"
#include "ofLog.h"
#include "ofSystemUtils.h"

namespace ui {

AssetPanel::AssetPanel(float x, float y, float width, float height)
    : UIPanel("Assets", x, y, width, height) {}

void AssetPanel::setupWithCache(render::ResourceCache& cache) {
  cache_ = &cache;

  // Rafraîchir les listes des assets
  refreshTextureList();
  refreshModelList();
}

void AssetPanel::setup() {
  // Initialiser les éléments GUI
  guiPanel_.setup("Assets");
  guiPanel_.setPosition(bounds_.x, bounds_.y);

  // Label section
  assetsLabel_.setup("=== ASSETS ===", "");

  // Boutons d'import
  importImageBtn_.setup("Import Image");
  importImageBtn_.addListener(this, &AssetPanel::onImportImageClicked);

  importModelBtn_.setup("Import 3D Model");
  importModelBtn_.addListener(this, &AssetPanel::onImportModelClicked);

  // Labels listes
  texturesListLabel_.setup("Textures:", "");
  modelsListLabel_.setup("Models:", "");

  // Ajouter au panel
  guiPanel_.add(&assetsLabel_);
  guiPanel_.add(&importImageBtn_);
  guiPanel_.add(&importModelBtn_);
  guiPanel_.add(&texturesListLabel_);
  guiPanel_.add(&modelsListLabel_);

  // --- Image Grid ---
  gridLabel_.setup("— Image Grid —", "");
  guiPanel_.add(&gridLabel_);

  gridRowsParam_.set("Rows", 5, 1, 20);
  guiPanel_.add(gridRowsParam_);

  gridColsParam_.set("Cols", 5, 1, 20);
  guiPanel_.add(gridColsParam_);

  gridSpacingParam_.set("Spacing (px)", 10.0f, 0.0f, 100.0f);
  guiPanel_.add(gridSpacingParam_);

  createGridBtn_.setup("Create Image Grid");
  createGridBtn_.addListener(this, &AssetPanel::onCreateGridClicked);
  guiPanel_.add(&createGridBtn_);

  ofLogNotice("AssetPanel") << "✅ Panel Assets initialisé";
}

void AssetPanel::update() {}

void AssetPanel::draw() {
  if (!visible_) {
    return;
  }

  // Dessiner le panel ofxGui
  guiPanel_.draw();

  // Dessiner les listes d'assets en-dessous
  drawTextureList();
  drawModelList();
}

void AssetPanel::setTextureSelectCallback(std::function<void(std::shared_ptr<render::Texture>)> cb) {
  textureSelectCallback_ = cb;
}

void AssetPanel::setModelSelectCallback(
    std::function<void(std::shared_ptr<std::vector<render::MeshData>>, const std::string&)> cb) {
  modelSelectCallback_ = cb;
}

void AssetPanel::setImageGridCallback(
    std::function<void(std::shared_ptr<render::Texture>, int, int, float)> cb) {
  imageGridCallback_ = cb;
}

void AssetPanel::setTextureImportedCallback(std::function<void(std::shared_ptr<render::Texture>)> cb) {
  textureImportedCallback_ = cb;
}

void AssetPanel::onCreateGridClicked() {
  if (ignoreFirstClickGrid_) {
    ignoreFirstClickGrid_ = false;
    return;
  }

  if (selectedTextureIndex_ < 0 || selectedTextureIndex_ >= static_cast<int>(textures_.size())) {
    ofLogWarning("AssetPanel") << "⚠️ Aucune image sélectionnée pour créer une grille";
    return;
  }

  if (!imageGridCallback_) {
    ofLogError("AssetPanel") << "❌ Callback Image Grid non défini";
    return;
  }

  auto texture = textures_[selectedTextureIndex_];
  int rows = gridRowsParam_;
  int cols = gridColsParam_;
  float spacing = gridSpacingParam_;

  ofLogNotice("AssetPanel") << "🎨 Création grille " << rows << "x" << cols << " depuis "
                            << texture->getName();
  imageGridCallback_(texture, rows, cols, spacing);
}

void AssetPanel::onImportImageClicked() {
  // Ignorer si appelé pendant le setup (bug ofxButton)
  if (ignoreFirstClickImage_) {
    ignoreFirstClickImage_ = false;
    ofLogVerbose("AssetPanel") << "Premier appel ignoré (setup)";
    return;
  }

  if (!cache_) {
    ofLogError("AssetPanel") << "❌ ResourceCache non initialisé !";
    return;
  }

  // Ouvrir dialogue système pour sélectionner une image
  ofFileDialogResult result = ofSystemLoadDialog("Sélectionner une image (PNG/JPG)", false, ofToDataPath(""));

  // Vérifier si l'utilisateur a annulé
  if (!result.bSuccess) {
    ofLogVerbose("AssetPanel") << "Import annulé par l'utilisateur";
    return;
  }

  // Charger la texture via ResourceCache
  std::string path = result.getPath();
  auto texture = cache_->loadTexture(path);

  if (texture) {
    ofLogNotice("AssetPanel") << "✅ Texture importée: " << texture->getName();

    // Rafraîchir la liste
    refreshTextureList();

    // Sélectionner automatiquement la nouvelle texture
    selectedTextureIndex_ = static_cast<int>(textures_.size()) - 1;

    // ✨ NOUVEAU : Appeler le callback de post-processing (génération des filtres)
    if (textureImportedCallback_) {
      textureImportedCallback_(texture);
    }

    // Rafraîchir à nouveau la liste pour inclure les textures filtrées
    refreshTextureList();

    // Appeler le callback de sélection
    if (textureSelectCallback_) {
      textureSelectCallback_(texture);
    }
  } else {
    ofLogError("AssetPanel") << "❌ Échec de l'import: " << path;
  }
}

void AssetPanel::onImportModelClicked() {
  // Ignorer si appelé pendant le setup (bug ofxButton)
  if (ignoreFirstClickModel_) {
    ignoreFirstClickModel_ = false;
    ofLogVerbose("AssetPanel") << "Premier appel ignoré (setup)";
    return;
  }

  if (!cache_) {
    ofLogError("AssetPanel") << "❌ ResourceCache non initialisé !";
    return;
  }

  // Ouvrir dialogue système pour sélectionner un modèle 3D
  ofFileDialogResult result =
      ofSystemLoadDialog("Sélectionner un modèle 3D (.obj/.fbx/.dae)", false, ofToDataPath(""));

  // Vérifier si l'utilisateur a annulé
  if (!result.bSuccess) {
    ofLogVerbose("AssetPanel") << "Import annulé par l'utilisateur";
    return;
  }

  // Charger le modèle via ResourceCache
  std::string path = result.getPath();
  auto meshes = cache_->loadModel(path);

  if (meshes) {
    // Extraire le nom du fichier pour affichage
    size_t lastSlash = path.find_last_of("/\\");
    std::string fileName = (lastSlash != std::string::npos) ? path.substr(lastSlash + 1) : path;

    ofLogNotice("AssetPanel") << "✅ Modèle 3D importé: " << fileName << " (" << meshes->size()
                              << " mesh(es))";

    // Rafraîchir la liste
    refreshModelList();

    // Sélectionner automatiquement le nouveau modèle
    selectedModelIndex_ = static_cast<int>(models_.size()) - 1;

    // Appeler le callback
    if (modelSelectCallback_) {
      modelSelectCallback_(meshes, path);
    }
  } else {
    ofLogError("AssetPanel") << "❌ Échec de l'import: " << path;
  }
}

void AssetPanel::drawTextureList() {
  if (textures_.empty()) {
    return;
  }

  // Position de départ (sous le panel ofxGui)
  float startY = bounds_.y + guiPanel_.getHeight() + 10;
  float itemHeight = 30;
  float padding = 5;

  ofPushStyle();

  for (size_t i = 0; i < textures_.size(); ++i) {
    auto& tex = textures_[i];

    float y = startY + i * (itemHeight + padding);

    ofSetColor(60, 60, 60); // Gris foncé
    ofDrawRectangle(bounds_.x, y, bounds_.width, itemHeight);

    // Dessiner miniature (simple carré avec texture)
    if (tex->isAllocated()) {
      ofSetColor(255);
      tex->bind();
      ofDrawRectangle(bounds_.x + 5, y + 5, 20, 20);
      tex->unbind();
    }

    // Dessiner nom de la texture
    ofSetColor(255);
    std::string label = tex->getName();

    // Tronquer si trop long
    if (label.length() > 25) {
      label = label.substr(0, 22) + "...";
    }

    ofDrawBitmapString(label, bounds_.x + 30, y + 18);

    // Détecter clic sur l'item
    if (ofGetMousePressed(OF_MOUSE_BUTTON_LEFT)) {
      glm::vec2 mouse(ofGetMouseX(), ofGetMouseY());
      ofRectangle itemRect(bounds_.x, y, bounds_.width, itemHeight);

      if (itemRect.inside(mouse)) {
        selectedTextureIndex_ = static_cast<int>(i);

        // Appeler callback
        if (textureSelectCallback_) {
          textureSelectCallback_(tex);
        }
      }
    }
  }

  ofPopStyle();
}

void AssetPanel::drawModelList() {
  if (models_.empty()) {
    return;
  }

  // Position de départ (sous la liste des textures)
  float startY = bounds_.y + guiPanel_.getHeight() + 10;
  if (!textures_.empty()) {
    startY += textures_.size() * 35; // 30 itemHeight + 5 padding
  }
  float itemHeight = 30;
  float padding = 5;

  ofPushStyle();

  for (size_t i = 0; i < models_.size(); ++i) {
    const auto& [path, meshes] = models_[i];

    // Extraire nom du fichier
    size_t lastSlash = path.find_last_of("/\\");
    std::string fileName = (lastSlash != std::string::npos) ? path.substr(lastSlash + 1) : path;

    float y = startY + i * (itemHeight + padding);

    ofSetColor(60, 60, 60); // Gris foncé
    ofDrawRectangle(bounds_.x, y, bounds_.width, itemHeight);

    // Dessiner icône (simple cube 3D)
    ofSetColor(200, 200, 200);
    ofDrawRectangle(bounds_.x + 5, y + 5, 20, 20);
    ofSetColor(150, 150, 150);
    ofDrawLine(bounds_.x + 8, y + 8, bounds_.x + 22, y + 22);
    ofDrawLine(bounds_.x + 22, y + 8, bounds_.x + 8, y + 22);

    // Dessiner nom du fichier + nombre de meshes
    ofSetColor(255);
    std::string label = fileName;

    // Tronquer si trop long
    if (label.length() > 20) {
      label = label.substr(0, 17) + "...";
    }

    label += " (" + std::to_string(meshes->size()) + ")";

    ofDrawBitmapString(label, bounds_.x + 30, y + 18);

    // Détecter clic sur l'item
    if (ofGetMousePressed(OF_MOUSE_BUTTON_LEFT)) {
      glm::vec2 mouse(ofGetMouseX(), ofGetMouseY());
      ofRectangle itemRect(bounds_.x, y, bounds_.width, itemHeight);

      if (itemRect.inside(mouse)) {
        selectedModelIndex_ = static_cast<int>(i);

        // Appeler callback
        if (modelSelectCallback_) {
          modelSelectCallback_(meshes, path);
        }
      }
    }
  }

  ofPopStyle();
}

void AssetPanel::refreshTextureList() {
  if (!cache_) {
    return;
  }

  textures_ = cache_->getAllTextures();
  ofLogVerbose("AssetPanel") << "📋 Liste rafraîchie: " << textures_.size() << " texture(s)";
}

void AssetPanel::refreshModelList() {
  if (!cache_) {
    return;
  }

  models_ = cache_->getAllModels();
  ofLogVerbose("AssetPanel") << "📋 Liste rafraîchie: " << models_.size() << " modèle(s)";
}

} // namespace ui
