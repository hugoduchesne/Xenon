/**
 * @file VariantManager.cpp
 * @brief Implémentation du gestionnaire de variants
 * @date 2025-01-17
 */

#include "VariantManager.h"

#include "ofLog.h"
#include "scene/Object3D.h"


namespace rendering {

// Définition du vecteur vide static
const std::vector<Variant> VariantManager::emptyVariants_;

VariantManager::VariantManager() {
  initializeDefaultVariants();
}

void VariantManager::registerVariants(const std::string& meshType, const std::vector<Variant>& variants) {
  variants_[meshType] = variants;
  ofLogNotice("VariantManager") << "Registered " << variants.size() << " variants for " << meshType;
}

void VariantManager::addVariant(const std::string& meshType, const Variant& variant) {
  variants_[meshType].push_back(variant);
  ofLogNotice("VariantManager") << "Added variant '" << variant.name << "' to " << meshType;
}

const std::vector<Variant>& VariantManager::getVariants(const std::string& meshType) const {
  auto it = variants_.find(meshType);
  if (it != variants_.end()) {
    return it->second;
  }
  return emptyVariants_;
}

const Variant* VariantManager::getVariantByName(const std::string& meshType,
                                                const std::string& variantName) const {
  const auto& variants = getVariants(meshType);
  for (const auto& variant : variants) {
    if (variant.name == variantName) {
      return &variant;
    }
  }
  return nullptr;
}

const Variant* VariantManager::getVariantByIndex(const std::string& meshType, int index) const {
  const auto& variants = getVariants(meshType);
  if (index >= 0 && index < static_cast<int>(variants.size())) {
    return &variants[index];
  }
  return nullptr;
}

void VariantManager::applyVariant(scene::Object3D* obj, const Variant& variant) const {
  if (!obj) {
    ofLogWarning("VariantManager") << "applyVariant() called with null object";
    return;
  }

  variant.applyTo(obj);
  ofLogNotice("VariantManager") << "Applied variant '" << variant.name << "' to " << obj->getName();
}

bool VariantManager::applyVariantByName(scene::Object3D* obj,
                                        const std::string& meshType,
                                        const std::string& variantName) const {
  if (!obj) {
    ofLogWarning("VariantManager") << "applyVariantByName() called with null object";
    return false;
  }

  const Variant* variant = getVariantByName(meshType, variantName);
  if (!variant) {
    ofLogWarning("VariantManager") << "Variant '" << variantName << "' not found for " << meshType;
    return false;
  }

  applyVariant(obj, *variant);
  return true;
}

bool VariantManager::applyVariantByIndex(scene::Object3D* obj, const std::string& meshType, int index) const {
  if (!obj) {
    ofLogWarning("VariantManager") << "applyVariantByIndex() called with null object";
    return false;
  }

  const Variant* variant = getVariantByIndex(meshType, index);
  if (!variant) {
    ofLogWarning("VariantManager") << "Variant index " << index << " out of range for " << meshType;
    return false;
  }

  applyVariant(obj, *variant);
  return true;
}

std::vector<std::string> VariantManager::getAllMeshTypes() const {
  std::vector<std::string> types;
  types.reserve(variants_.size());

  for (const auto& pair : variants_) {
    types.push_back(pair.first);
  }

  return types;
}

void VariantManager::clear() {
  variants_.clear();
  ofLogNotice("VariantManager") << "Cleared all variants";
}

void VariantManager::initializeDefaultVariants() {
  // Récupérer tous les presets
  auto allPresets = Variant::getAllPresets();

  // Enregistrer pour les primitives 3D
  registerVariants("Sphere", allPresets);
  registerVariants("Cube", allPresets);

  // Enregistrer pour les primitives 2D (tous les presets aussi)
  registerVariants("Rectangle", allPresets);
  registerVariants("Ellipse", allPresets);
  registerVariants("Polygon", allPresets);
  registerVariants("Star", allPresets);
  registerVariants("Triangle", allPresets);

  // Pour les lignes, seulement les variants adaptés
  std::vector<Variant> lineVariants = {Variant::Wireframe(), Variant::Neon(), Variant::Default()};
  registerVariants("Line", lineVariants);

  ofLogNotice("VariantManager") << "Initialized default variants for all primitive types";
}

} // namespace rendering
