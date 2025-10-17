/**
 * @file Texture.cpp
 * @brief Implémentation de Texture
 * @date 2025-01-17
 */

#include "Texture.h"

#include "ofLog.h"

namespace render {

bool Texture::loadFromFile(const std::string& path) {
  // 1. Charger l'image avec ofImage
  ofImage img;

  // Désactiver ARB textures pour utiliser des coordonnées UV normalisées (0-1)
  ofDisableArbTex();

  if (!img.load(path)) {
    ofLogError("Texture") << "Échec du chargement: " << path;
    ofEnableArbTex(); // Restaurer l'état par défaut
    return false;
  }

  // 2. Extraire le nom du fichier (sans chemin)
  size_t lastSlash = path.find_last_of("/\\");
  name_ = (lastSlash != std::string::npos) ? path.substr(lastSlash + 1) : path;

  // 3. Récupérer la texture OpenGL
  texture_ = img.getTexture();

  // Réactiver ARB textures (restaurer l'état par défaut d'OF)
  ofEnableArbTex();

  // 4. Stocker les métadonnées
  path_ = path;
  size_ = glm::ivec2(texture_.getWidth(), texture_.getHeight());

  ofLogNotice("Texture") << "✅ Texture chargée: " << name_ << " (" << size_.x << "x" << size_.y << " px)";

  return true;
}

void Texture::bind() const {
  if (texture_.isAllocated()) {
    texture_.bind();
  }
}

void Texture::unbind() const {
  if (texture_.isAllocated()) {
    texture_.unbind();
  }
}

} // namespace render
