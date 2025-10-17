/**
 * @file Variant.cpp
 * @brief Implémentation du système de variants visuels
 * @date 2025-01-17
 */

#include "Variant.h"

#include "scene/Object3D.h"

namespace rendering {

void Variant::applyTo(scene::Object3D* obj) const {
  if (!obj) {
    return;
  }

  // Appliquer le matériau
  material.applyTo(obj);

  // Appliquer les paramètres géométriques
  if (geometry.scale != 1.0f) {
    glm::vec3 currentScale = obj->getLocalScale();
    obj->setLocalScale(currentScale * geometry.scale);
  }

  // Les subdivisions et déformations seraient appliquées ici
  // si la géométrie procédurale était implémentée
  // (hors scope pour cette feature)
}

// ========== PRESETS PRÉDÉFINIS ==========

Variant Variant::Metal() {
  Variant v;
  v.name = "Metal";
  v.material = Material::Metal();
  return v;
}

Variant Variant::Plastic() {
  Variant v;
  v.name = "Plastic";
  v.material = Material::Plastic();
  return v;
}

Variant Variant::Gold() {
  Variant v;
  v.name = "Gold";
  v.material = Material::Gold();
  return v;
}

Variant Variant::Wireframe() {
  Variant v;
  v.name = "Wireframe";
  v.material = Material::Wireframe();
  return v;
}

Variant Variant::Glass() {
  Variant v;
  v.name = "Glass";
  v.material = Material::Glass();
  return v;
}

Variant Variant::Neon() {
  Variant v;
  v.name = "Neon";

  // Matériau néon : très brillant, émissif
  Material m;
  m.name = "Neon";
  m.diffuseColor = ofColor(0, 255, 255); // Cyan brillant
  m.specularColor = ofColor(255, 255, 255, 255);
  m.shininess = 128.0f;
  m.wireframe = false;

  v.material = m;
  return v;
}

Variant Variant::Cartoon() {
  Variant v;
  v.name = "Cartoon";

  // Matériau cartoon : flat shading, couleurs vives
  Material m;
  m.name = "Cartoon";
  m.diffuseColor = ofColor(255, 150, 50); // Orange vif
  m.specularColor = ofColor(255, 255, 255, 50);
  m.shininess = 8.0f; // Peu de brillance
  m.wireframe = false;

  v.material = m;
  return v;
}

Variant Variant::Stone() {
  Variant v;
  v.name = "Stone";

  // Matériau pierre : gris, mat
  Material m;
  m.name = "Stone";
  m.diffuseColor = ofColor(120, 120, 130); // Gris pierre
  m.specularColor = ofColor(150, 150, 150, 50);
  m.shininess = 16.0f; // Légère brillance
  m.wireframe = false;

  v.material = m;
  return v;
}

Variant Variant::Wood() {
  Variant v;
  v.name = "Wood";

  // Matériau bois : marron chaleureux, mat
  Material m;
  m.name = "Wood";
  m.diffuseColor = ofColor(139, 90, 43); // Marron bois
  m.specularColor = ofColor(200, 180, 150, 30);
  m.shininess = 12.0f; // Peu de brillance
  m.wireframe = false;

  v.material = m;
  return v;
}

Variant Variant::Default() {
  Variant v;
  v.name = "Default";
  v.material = Material::Default();
  return v;
}

std::vector<Variant> Variant::getAllPresets() {
  return {Default(), Metal(), Plastic(), Gold(), Glass(), Wireframe(), Neon(), Cartoon(), Stone(), Wood()};
}

} // namespace rendering
