#pragma once

#include "Object3D.h"
#include "ofColor.h"
#include "ofEasyCam.h"
#include "primitives/utils/Bounds2D.h"
#include "render/Texture.h"

#include <glm/glm.hpp>
#include <memory>

namespace scene {

/**
 * @brief Classe de base pour tous les objets 2D
 *
 * Les objets 2D sont des plans 3D avec Z=0 forcé.
 * Ils héritent de Object3D mais fournissent une interface 2D simplifiée.
 *
 * Fournit les fonctionnalités communes :
 * - Transformation 2D (position X/Y, rotation Z, échelle X/Y)
 * - Bounding box 2D
 * - Test de collision
 * - Propriétés de style (fill, stroke)
 */
class Object2D : public Object3D {
public:
  explicit Object2D(const std::string& name = "Object2D");
  virtual ~Object2D() = default;

  // Interface 2D héritée de SceneObject (délègue automatiquement à SceneNode)

  /**
   * @brief Calcule la bounding box locale 2D (sans transformation)
   * Méthode helper pour les objets 2D
   */
  virtual scene::Bounds2D boundsLocal2D() const = 0;

  /**
   * @brief Calcule la bounding box locale 3D (override de Object3D)
   * Convertit automatiquement la bounding box 2D en 3D avec Z=0
   */
  scene::Bounds3D boundsLocal() const override;

  /**
   * @brief Calcule la bounding box 2D dans l'espace monde (avec transformation)
   * Version optimisée 2D
   */
  scene::Bounds2D boundsWorld2D() const;

  /**
   * @brief Test de collision avec un point en coordonnées monde (2D)
   * Override de la version 3D pour optimiser le test en 2D
   */
  bool hitTest(glm::vec2 worldPoint) const override;

  /**
   * @brief Test de collision 3D avec projection sur le plan Z de l'objet
   * @note Accepte ofCamera (base class) pour compatibilité LSP
   */
  bool hitTest3D(glm::vec2 screenPoint, const ofCamera& camera, const ofRectangle& viewport) const;

  /**
   * @brief Rendu de la bounding box 2D (debug)
   */
  void drawBounds(const ofColor& color = ofColor::yellow) const;

  /**
   * @brief Rendu de la bounding box 3D (debug) avec caméra
   * @note Accepte ofCamera (base class) pour compatibilité LSP
   */
  void drawBounds3D(const ofCamera& camera, const ofColor& color = ofColor::yellow) const;

  /**
   * @brief Projeter un point 3D sur l'écran
   */
  glm::vec2 project3DToScreen(const glm::vec3& worldPos) const;

  // Propriétés de style
  ofColor getFillColor() const {
    return fillColor_;
  }

  void setFillColor(const ofColor& color) {
    fillColor_ = color;
  }

  ofColor getStrokeColor() const {
    return strokeColor_;
  }

  void setStrokeColor(const ofColor& color) {
    strokeColor_ = color;
  }

  float getStrokeWidth() const {
    return strokeWidth_;
  }

  void setStrokeWidth(float width) {
    strokeWidth_ = width;
  }

  bool isFilled() const {
    return filled_;
  }

  void setFilled(bool filled) {
    filled_ = filled;
  }

  // ========== Gestion des textures ==========

  /**
   * @brief Définit la texture de l'objet
   * @param tex Shared pointer vers texture (nullptr pour retirer la texture)
   * @post Si tex != nullptr, l'objet sera rendu avec la texture
   * @post Si tex == nullptr, l'objet sera rendu avec fillColor_
   */
  void setTexture(std::shared_ptr<render::Texture> tex) {
    texture_ = tex;
  }

  /**
   * @brief Obtient la texture actuelle
   * @return Shared pointer vers texture (peut être nullptr)
   */
  std::shared_ptr<render::Texture> getTexture() const {
    return texture_;
  }

  /**
   * @brief Teste si l'objet a une texture
   * @return true si texture != nullptr, false sinon
   */
  bool hasTexture() const {
    return texture_ != nullptr;
  }

protected:
  /**
   * @brief Applique la transformation 3D OpenGL (position, rotation, scale)
   * @note Helper commun pour toutes les primitives 2D
   * @note À appeler dans draw() entre ofPushMatrix() et le rendu géométrique
   */
  void applyTransform3D() const;

  // Propriétés de style 2D (en plus des propriétés 3D héritées)
  ofColor fillColor_ = ofColor(200, 200, 200, 180);
  ofColor strokeColor_ = ofColor(100, 100, 100, 255);
  float strokeWidth_ = 2.0f;
  bool filled_ = true;

  /**
   * @brief Texture partagée (peut être nullptr)
   * @details Plusieurs objets peuvent partager la même texture (économie mémoire).
   * Si nullptr, l'objet est rendu avec fillColor_ uniquement.
   */
  std::shared_ptr<render::Texture> texture_;
};

} // namespace scene
