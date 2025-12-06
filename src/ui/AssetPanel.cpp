/**
 * @file AssetPanel.cpp
 * @brief Implementation of the Assets panel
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

  // Refresh asset lists
  refreshTextureList();
  refreshModelList();
}

void AssetPanel::setup() {
  // Initialize GUI elements
  guiPanel_.setup("Assets");
  guiPanel_.setPosition(bounds_.x, bounds_.y);

  // Label section
  assetsLabel_.setup("=== ASSETS ===", "");

  // Import buttons
  importImageBtn_.setup("Import Image");
  importImageBtn_.addListener(this, &AssetPanel::onImportImageClicked);

  importModelBtn_.setup("Import 3D Model");
  importModelBtn_.addListener(this, &AssetPanel::onImportModelClicked);

  // List labels
  texturesListLabel_.setup("Textures:", "");
  modelsListLabel_.setup("Models:", "");

  // Add to panel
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

  ofLogNotice("AssetPanel") << "Assets Panel initialized";
}

void AssetPanel::update() {}

void AssetPanel::draw() {
  if (!visible_) {
    return;
  }

  // Draw ofxGui panel
  guiPanel_.draw();

  // Draw asset lists below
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
    ofLogWarning("AssetPanel") << "No image selected to create grid";
    return;
  }

  if (!imageGridCallback_) {
    ofLogError("AssetPanel") << "Image Grid callback not defined";
    return;
  }

  auto texture = textures_[selectedTextureIndex_];
  int rows = gridRowsParam_;
  int cols = gridColsParam_;
  float spacing = gridSpacingParam_;

  ofLogNotice("AssetPanel") << "Creating " << rows << "x" << cols << " grid from "
                            << texture->getName();
  imageGridCallback_(texture, rows, cols, spacing);
}

void AssetPanel::onImportImageClicked() {
  // Ignore if called during setup (ofxButton bug)
  if (ignoreFirstClickImage_) {
    ignoreFirstClickImage_ = false;
    ofLogVerbose("AssetPanel") << "First call ignored (setup)";
    return;
  }

  if (!cache_) {
    ofLogError("AssetPanel") << "ResourceCache not initialized!";
    return;
  }

  // Open system dialog to select an image
  ofFileDialogResult result = ofSystemLoadDialog("Select an image (PNG/JPG)", false, ofToDataPath(""));

  // Check if user cancelled
  if (!result.bSuccess) {
    ofLogVerbose("AssetPanel") << "Import cancelled by user";
    return;
  }

  // Load texture via ResourceCache
  std::string path = result.getPath();
  auto texture = cache_->loadTexture(path);

  if (texture) {
    ofLogNotice("AssetPanel") << "Texture imported: " << texture->getName();

    // Refresh list
    refreshTextureList();

    // Automatically select the new texture
    selectedTextureIndex_ = static_cast<int>(textures_.size()) - 1;

    // Call post-processing callback (filter generation)
    if (textureImportedCallback_) {
      textureImportedCallback_(texture);
    }

    // Refresh list again to include filtered textures
    refreshTextureList();

    // Call selection callback
    if (textureSelectCallback_) {
      textureSelectCallback_(texture);
    }
  } else {
    ofLogError("AssetPanel") << "Failed to import: " << path;
  }
}

void AssetPanel::onImportModelClicked() {
  // Ignore if called during setup (ofxButton bug)
  if (ignoreFirstClickModel_) {
    ignoreFirstClickModel_ = false;
    ofLogVerbose("AssetPanel") << "First call ignored (setup)";
    return;
  }

  if (!cache_) {
    ofLogError("AssetPanel") << "ResourceCache not initialized!";
    return;
  }

  // Open system dialog to select a 3D model
  ofFileDialogResult result =
      ofSystemLoadDialog("Select a 3D model (.obj/.fbx/.dae)", false, ofToDataPath(""));

  // Check if user cancelled
  if (!result.bSuccess) {
    ofLogVerbose("AssetPanel") << "Import cancelled by user";
    return;
  }

  // Load model via ResourceCache
  std::string path = result.getPath();
  auto meshes = cache_->loadModel(path);

  if (meshes) {
    // Extract filename for display
    size_t lastSlash = path.find_last_of("/\\");
    std::string fileName = (lastSlash != std::string::npos) ? path.substr(lastSlash + 1) : path;

    ofLogNotice("AssetPanel") << "3D Model imported: " << fileName << " (" << meshes->size()
                              << " mesh(es))";

    // Refresh list
    refreshModelList();

    // Automatically select the new model
    selectedModelIndex_ = static_cast<int>(models_.size()) - 1;

    // Call callback
    if (modelSelectCallback_) {
      modelSelectCallback_(meshes, path);
    }
  } else {
    ofLogError("AssetPanel") << "Failed to import: " << path;
  }
}

void AssetPanel::drawTextureList() {
  if (textures_.empty()) {
    return;
  }

  // Starting position (below ofxGui panel)
  float startY = bounds_.y + guiPanel_.getHeight() + 10;
  float itemHeight = 30;
  float padding = 5;

  ofPushStyle();

  for (size_t i = 0; i < textures_.size(); ++i) {
    auto& tex = textures_[i];

    float y = startY + i * (itemHeight + padding);

    ofSetColor(60, 60, 60); // Dark gray
    ofDrawRectangle(bounds_.x, y, bounds_.width, itemHeight);

    // Draw thumbnail (simple square with texture)
    if (tex->isAllocated()) {
      ofSetColor(255);
      tex->bind();
      ofDrawRectangle(bounds_.x + 5, y + 5, 20, 20);
      tex->unbind();
    }

    // Draw texture name
    ofSetColor(255);
    std::string label = tex->getName();

    // Truncate if too long
    if (label.length() > 25) {
      label = label.substr(0, 22) + "...";
    }

    ofDrawBitmapString(label, bounds_.x + 30, y + 18);

    // Detect click on item
    if (ofGetMousePressed(OF_MOUSE_BUTTON_LEFT)) {
      glm::vec2 mouse(ofGetMouseX(), ofGetMouseY());
      ofRectangle itemRect(bounds_.x, y, bounds_.width, itemHeight);

      if (itemRect.inside(mouse)) {
        selectedTextureIndex_ = static_cast<int>(i);

        // Call callback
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

  // Starting position (below texture list)
  float startY = bounds_.y + guiPanel_.getHeight() + 10;
  if (!textures_.empty()) {
    startY += textures_.size() * 35; // 30 itemHeight + 5 padding
  }
  float itemHeight = 30;
  float padding = 5;

  ofPushStyle();

  for (size_t i = 0; i < models_.size(); ++i) {
    const auto& [path, meshes] = models_[i];

    // Extract filename
    size_t lastSlash = path.find_last_of("/\\");
    std::string fileName = (lastSlash != std::string::npos) ? path.substr(lastSlash + 1) : path;

    float y = startY + i * (itemHeight + padding);

    ofSetColor(60, 60, 60); // Dark gray
    ofDrawRectangle(bounds_.x, y, bounds_.width, itemHeight);

    // Draw icon (simple 3D cube)
    ofSetColor(200, 200, 200);
    ofDrawRectangle(bounds_.x + 5, y + 5, 20, 20);
    ofSetColor(150, 150, 150);
    ofDrawLine(bounds_.x + 8, y + 8, bounds_.x + 22, y + 22);
    ofDrawLine(bounds_.x + 22, y + 8, bounds_.x + 8, y + 22);

    // Draw filename + mesh count
    ofSetColor(255);
    std::string label = fileName;

    // Truncate if too long
    if (label.length() > 20) {
      label = label.substr(0, 17) + "...";
    }

    label += " (" + std::to_string(meshes->size()) + ")";

    ofDrawBitmapString(label, bounds_.x + 30, y + 18);

    // Detect click on item
    if (ofGetMousePressed(OF_MOUSE_BUTTON_LEFT)) {
      glm::vec2 mouse(ofGetMouseX(), ofGetMouseY());
      ofRectangle itemRect(bounds_.x, y, bounds_.width, itemHeight);

      if (itemRect.inside(mouse)) {
        selectedModelIndex_ = static_cast<int>(i);

        // Call callback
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
  ofLogVerbose("AssetPanel") << "List refreshed: " << textures_.size() << " texture(s)";
}

void AssetPanel::refreshModelList() {
  if (!cache_) {
    return;
  }

  models_ = cache_->getAllModels();
  ofLogVerbose("AssetPanel") << "List refreshed: " << models_.size() << " model(s)";
}

} // namespace ui
