#include "History.h"

#include "ofLog.h"

namespace editor {

void History::execute(std::unique_ptr<Command> cmd) {
  if (!cmd) {
    ofLogWarning("History") << "Tentative d'exécuter une commande nulle";
    return;
  }

  // Exécuter la commande
  cmd->execute();

  // Tenter de fusionner avec la dernière commande
  if (!undoStack_.empty()) {
    Command* lastCmd = undoStack_.back().get();
    if (lastCmd->merge(cmd.get())) {
      // Fusion réussie, pas besoin d'ajouter la nouvelle commande
      ofLogVerbose("History") << "Commande fusionnée : " << cmd->getLabel();
      return;
    }
  }

  // Ajouter la commande à la pile undo
  undoStack_.push_back(std::move(cmd));

  // Effacer la pile redo (nouvelle branche d'historique)
  if (!redoStack_.empty()) {
    ofLogVerbose("History") << "Pile redo effacée (" << redoStack_.size() << " commandes)";
    redoStack_.clear();
  }

  // Limiter la taille de l'historique
  while (undoStack_.size() > maxSize_) {
    ofLogVerbose("History") << "Suppression commande ancienne : " << undoStack_.front()->getLabel();
    undoStack_.erase(undoStack_.begin());
  }

  ofLogVerbose("History") << "Commande exécutée : " << undoStack_.back()->getLabel()
                          << " (undo stack: " << undoStack_.size() << ")";
}

void History::record(std::unique_ptr<Command> cmd) {
  if (!cmd) {
    ofLogWarning("History") << "Tentative d'enregistrer une commande nulle";
    return;
  }

  // NE PAS exécuter la commande (déjà appliquée par le Tool)

  // NE PAS fusionner avec record() : chaque appel = une action complète (un drag entier)
  // Le merge est réservé pour execute() (drags continus dans la même action)

  // Ajouter la commande à la pile undo
  undoStack_.push_back(std::move(cmd));

  // Effacer la pile redo (nouvelle branche d'historique)
  if (!redoStack_.empty()) {
    ofLogVerbose("History") << "Pile redo effacée (" << redoStack_.size() << " commandes)";
    redoStack_.clear();
  }

  // Limiter la taille de l'historique
  while (undoStack_.size() > maxSize_) {
    ofLogVerbose("History") << "Suppression commande ancienne : " << undoStack_.front()->getLabel();
    undoStack_.erase(undoStack_.begin());
  }

  ofLogVerbose("History") << "Commande enregistrée : " << undoStack_.back()->getLabel()
                          << " (undo stack: " << undoStack_.size() << ")";
}

void History::undo() {
  if (!canUndo()) {
    ofLogWarning("History") << "Impossible d'annuler : pile undo vide";
    return;
  }

  // Récupérer la dernière commande
  auto cmd = std::move(undoStack_.back());
  undoStack_.pop_back();

  // Annuler la commande
  std::string label = cmd->getLabel();
  cmd->undo();

  // Déplacer vers la pile redo
  redoStack_.push_back(std::move(cmd));

  ofLogVerbose("History") << "Undo : " << label << " (undo: " << undoStack_.size()
                          << ", redo: " << redoStack_.size() << ")";
}

void History::redo() {
  if (!canRedo()) {
    ofLogWarning("History") << "Impossible de refaire : pile redo vide";
    return;
  }

  // Récupérer la dernière commande annulée
  auto cmd = std::move(redoStack_.back());
  redoStack_.pop_back();

  // Ré-exécuter la commande
  std::string label = cmd->getLabel();
  cmd->execute();

  // Déplacer vers la pile undo
  undoStack_.push_back(std::move(cmd));

  ofLogVerbose("History") << "Redo : " << label << " (undo: " << undoStack_.size()
                          << ", redo: " << redoStack_.size() << ")";
}

void History::clear() {
  size_t undoCount = undoStack_.size();
  size_t redoCount = redoStack_.size();

  undoStack_.clear();
  redoStack_.clear();

  ofLogNotice("History") << "Historique effacé (" << undoCount << " undo, " << redoCount << " redo)";
}

} // namespace editor
