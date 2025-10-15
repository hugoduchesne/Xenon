#include "GroupManager.h"

#include "GroupNode.h"
#include "SceneManager.h"
#include "SelectionManager.h"
#include "ofMain.h"

namespace scene {

GroupManager::GroupManager(SceneManager& sceneManager, SelectionManager& selectionManager)
    : sceneManager_(sceneManager), selectionManager_(selectionManager) {}

GroupNode* GroupManager::groupSelectedObjects() {
  auto selectedObjects = selectionManager_.getSelectedObjects();

  if (selectedObjects.size() < 2) {
    ofLogWarning("GroupManager") << "Sélectionnez au moins 2 objets pour créer un groupe";
    return nullptr;
  }

  // Créer un GroupNode
  std::string groupName = "Group_" + std::to_string(groupCounter_++);
  auto group = std::make_unique<GroupNode>(groupName);

  // Calculer position moyenne pour le groupe
  glm::vec3 avgPosition(0.0f);
  for (auto* obj : selectedObjects) {
    glm::vec3 pos = obj->getLocalPosition();
    ofLogNotice("GroupManager") << "Objet " << obj->getName() << " - LocalPos: (" << pos.x << ", " << pos.y
                                << ", " << pos.z << ")";
    avgPosition += pos;
  }
  avgPosition /= static_cast<float>(selectedObjects.size());
  ofLogNotice("GroupManager") << "Position moyenne du groupe : (" << avgPosition.x << ", " << avgPosition.y
                              << ", " << avgPosition.z << ")";
  group->setLocalPosition(avgPosition);

  // 1. Ajouter le groupe à la scène
  // Cast explicit de unique_ptr<GroupNode> vers unique_ptr<SceneObject>
  GroupNode* groupPtr = group.release(); // Transférer ownership
  auto* addedPtr = sceneManager_.addObject(std::unique_ptr<SceneObject>(groupPtr));

  // Utiliser le pointeur retourné par addObject (même si c'est le même)
  groupPtr = dynamic_cast<GroupNode*>(addedPtr);

  if (!groupPtr) {
    ofLogError("GroupManager") << "Erreur : impossible de caster le groupe ajouté";
    return nullptr;
  }

  // 2. Déplacer les objets sélectionnés comme enfants du groupe
  for (auto* obj : selectedObjects) {
    // Retirer de la scène root
    auto objOwnership = sceneManager_.extractObject(obj);

    if (!objOwnership) {
      continue; // Objet déjà supprimé ?
    }

    // Convertir position globale → locale (relative au groupe)
    glm::vec3 worldPos = obj->getWorldPosition();
    glm::vec3 localPos = worldPos - groupPtr->getLocalPosition();
    ofLogNotice("GroupManager") << "Enfant " << obj->getName() << " - WorldPos: (" << worldPos.x << ", "
                                << worldPos.y << ", " << worldPos.z << ")"
                                << " - LocalPos calculée: (" << localPos.x << ", " << localPos.y << ", "
                                << localPos.z << ")";
    obj->setLocalPosition(localPos);

    // Ajouter comme enfant (cast SceneObject* → SceneNode*)
    groupPtr->addChild(std::move(objOwnership));
  }

  // 3. Sélectionner le groupe
  selectionManager_.clearSelection();
  selectionManager_.select(groupPtr);

  ofLogNotice("GroupManager") << "Groupe créé : " << groupName << " avec " << selectedObjects.size()
                              << " objets";
  ofLogNotice("GroupManager") << "Groupe sélectionné : " << (groupPtr ? groupPtr->getName() : "null");
  ofLogNotice("GroupManager") << "Nombre d'objets sélectionnés : "
                              << selectionManager_.getSelectedObjects().size();

  return groupPtr;
}

bool GroupManager::ungroupObjects(GroupNode* group) {
  if (!group) {
    ofLogWarning("GroupManager") << "ungroupObjects() appelé avec groupe null";
    return false;
  }

  ofLogNotice("GroupManager") << "Début ungroup de : " << group->getName();

  // 1. Récupérer tous les enfants
  auto& children = group->getChildren();

  ofLogNotice("GroupManager") << "Nombre d'enfants dans le groupe : " << children.size();

  std::vector<SceneObject*> extractedObjects;

  // 2. Extraire chaque enfant
  // Note: On fait une copie de la liste car removeChild modifie children_
  std::vector<SceneNode*> childrenCopy;
  for (const auto& child : children) {
    childrenCopy.push_back(child.get());
  }

  for (auto* child : childrenCopy) {
    ofLogNotice("GroupManager") << "Traitement enfant...";

    // Vérifier que c'est bien un SceneObject avant de retirer
    auto* sceneObj = dynamic_cast<SceneObject*>(child);
    if (!sceneObj) {
      ofLogWarning("GroupManager") << "Enfant n'est pas un SceneObject, skip";
      continue; // Skip si ce n'est pas un SceneObject
    }

    ofLogNotice("GroupManager") << "Enfant est un SceneObject : " << sceneObj->getName();

    // Convertir position locale → globale
    glm::vec3 worldPos = child->getWorldPosition();
    glm::vec3 worldRot = child->getWorldRotation();
    glm::vec3 worldScale = child->getWorldScale();

    ofLogNotice("GroupManager") << "Position mondiale calculée : " << worldPos.x << ", " << worldPos.y << ", "
                                << worldPos.z;

    // Retirer du groupe
    auto childOwnership = group->removeChild(child);

    if (!childOwnership) {
      ofLogWarning("GroupManager") << "removeChild a retourné nullptr";
      continue;
    }

    ofLogNotice("GroupManager") << "Enfant retiré du groupe";

    // Cast du unique_ptr<SceneNode> vers unique_ptr<SceneObject>
    // Note: On sait que c'est un SceneObject car on a vérifié plus haut
    SceneObject* rawPtr = static_cast<SceneObject*>(childOwnership.release());
    auto sceneObjOwnership = std::unique_ptr<SceneObject>(rawPtr);

    // Appliquer transformation mondiale
    rawPtr->setLocalPosition(worldPos);
    rawPtr->setLocalRotation(worldRot);
    rawPtr->setLocalScale(worldScale);

    ofLogNotice("GroupManager") << "Transformations appliquées";

    // Ajouter à la scène root
    auto* ptr = sceneManager_.addObject(std::move(sceneObjOwnership));
    extractedObjects.push_back(ptr);

    ofLogNotice("GroupManager") << "Enfant ajouté à la scène root";
  }

  // 3. Clear sélection AVANT de supprimer le groupe (sinon crash si groupe sélectionné)
  ofLogNotice("GroupManager") << "Clear de la sélection...";
  selectionManager_.clearSelection();

  // 4. Supprimer le groupe
  ofLogNotice("GroupManager") << "Suppression du groupe de la scène...";
  sceneManager_.removeObject(group);
  ofLogNotice("GroupManager") << "Groupe supprimé";

  // 5. Sélectionner les objets extraits
  ofLogNotice("GroupManager") << "Sélection des " << extractedObjects.size() << " objets extraits...";
  for (auto* obj : extractedObjects) {
    if (obj) {
      selectionManager_.select(obj, true); // true = addToSelection
    }
  }

  ofLogNotice("GroupManager") << "Groupe dissout : " << extractedObjects.size() << " objets libérés";

  return true;
}

} // namespace scene
