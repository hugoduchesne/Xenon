#pragma once

#include "ofColor.h"

#include <string>


namespace rendering {

/**
 * @brief Matériau pour les objets 3D (variants visuels)
 *
 * Permet de créer différents variants d'un même objet 3D
 * en modifiant ses propriétés visuelles
 */
struct Material {
  std::string name = "Default";
  ofColor diffuseColor = ofColor::white;
  ofColor specularColor = ofColor::white;
  float shininess = 32.0f;
  bool wireframe = false;

  // Presets prédéfinis (4+ variants)
  static Material Default() {
    Material m;
    m.name = "Default";
    m.diffuseColor = ofColor(200, 200, 200);
    m.specularColor = ofColor::white;
    m.shininess = 32.0f;
    m.wireframe = false;
    return m;
  }

  static Material Metal() {
    Material m;
    m.name = "Metal";
    m.diffuseColor = ofColor(180, 180, 200);
    m.specularColor = ofColor(255, 255, 255, 200);
    m.shininess = 128.0f;
    m.wireframe = false;
    return m;
  }

  static Material Plastic() {
    Material m;
    m.name = "Plastic";
    m.diffuseColor = ofColor(255, 100, 100);
    m.specularColor = ofColor(255, 255, 255, 100);
    m.shininess = 64.0f;
    m.wireframe = false;
    return m;
  }

  static Material Gold() {
    Material m;
    m.name = "Gold";
    m.diffuseColor = ofColor(255, 215, 0);
    m.specularColor = ofColor(255, 255, 200);
    m.shininess = 96.0f;
    m.wireframe = false;
    return m;
  }

  static Material Wireframe() {
    Material m;
    m.name = "Wireframe";
    m.diffuseColor = ofColor(100, 255, 100);
    m.specularColor = ofColor::white;
    m.shininess = 0.0f;
    m.wireframe = true;
    return m;
  }

  static Material Glass() {
    Material m;
    m.name = "Glass";
    m.diffuseColor = ofColor(200, 230, 255, 100);
    m.specularColor = ofColor(255, 255, 255);
    m.shininess = 128.0f;
    m.wireframe = false;
    return m;
  }

  // Appliquer le matériau à un objet 3D
  template <typename T> void applyTo(T* object) const {
    if (object) {
      object->setColor(diffuseColor);
      object->setSpecularColor(specularColor);
      object->setShininess(shininess);
      object->setWireframe(wireframe);
    }
  }
};

} // namespace rendering
