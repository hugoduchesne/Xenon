/**
 * @file EventSystem.h
 * @brief Système d'événements dual-phase (Early/Late)
 * @date 2025-01-12
 *
 * @details Encapsule deux EventBus indépendants :
 * - **Early** : Input (souris, clavier, scroll)
 * - **Late** : UI, Scene, System (ViewportResized, FileDropped, etc.)
 *
 * Ordre d'exécution dans la boucle principale :
 * 1. pumpEarly() → traite les événements d'input
 * 2. pumpLate() → traite les événements de scène/UI
 */

#pragma once

#include "core/EventBus.h"

namespace core {

/**
 * @class EventSystem
 * @brief Gestionnaire d'événements avec deux phases distinctes
 *
 * @details Permet de séparer les événements d'input (Early) des événements
 * de scène/UI (Late) pour éviter les conflits de priorité.
 */
class EventSystem {
public:
  /**
   * @enum Phase
   * @brief Phase de livraison des événements
   */
  enum class Phase { Early, Late };

private:
  EventBus early_; ///< Bus pour événements d'input (clavier/souris/scroll)
  EventBus late_;  ///< Bus pour événements de scène/UI/système

public:
  // Abonnements ----------------------------------------------------------------

  /**
   * @brief Souscrit à un événement sur la phase Early (input)
   * @tparam E Type de l'événement
   * @param fn Callback appelé lors de la réception de E
   * @return Connection RAII (se désabonne automatiquement)
   */
  template <typename E> EventBus::Connection subscribeEarly(std::function<void(const E&)> fn) {
    return early_.subscribe<E>(std::move(fn));
  }

  /**
   * @brief Souscrit à un événement sur la phase Late (scène/UI)
   * @tparam E Type de l'événement
   * @param fn Callback appelé lors de la réception de E
   * @return Connection RAII (se désabonne automatiquement)
   */
  template <typename E> EventBus::Connection subscribeLate(std::function<void(const E&)> fn) {
    return late_.subscribe<E>(std::move(fn));
  }

  /**
   * @brief Souscrit à un événement (phase par défaut : Late)
   * @tparam E Type de l'événement
   * @param fn Callback appelé lors de la réception de E
   * @param p Phase (Early ou Late)
   * @return Connection RAII (se désabonne automatiquement)
   */
  template <typename E>
  EventBus::Connection subscribe(std::function<void(const E&)> fn, Phase p = Phase::Late) {
    return (p == Phase::Early) ? subscribeEarly<E>(std::move(fn)) : subscribeLate<E>(std::move(fn));
  }

  // Publication ----------------------------------------------------------------

  /**
   * @brief Poste un événement sur la phase Early (input)
   * @tparam E Type de l'événement
   * @param e Instance de l'événement (déplacée)
   * @post L'événement sera livré lors du prochain pumpEarly()
   * @note Thread-safe
   */
  template <typename E> void postEarly(E e) {
    early_.post<E>(std::move(e));
  }

  /**
   * @brief Poste un événement sur la phase Late (scène/UI)
   * @tparam E Type de l'événement
   * @param e Instance de l'événement (déplacée)
   * @post L'événement sera livré lors du prochain pumpLate()
   * @note Thread-safe
   */
  template <typename E> void postLate(E e) {
    late_.post<E>(std::move(e));
  }

  /**
   * @brief Poste un événement (phase par défaut : Late)
   * @tparam E Type de l'événement
   * @param e Instance de l'événement (déplacée)
   * @param p Phase (Early ou Late)
   * @post L'événement sera livré lors du prochain pump() correspondant
   * @note Thread-safe
   * @note Rarement utilisé, préférer postEarly()/postLate() pour plus de clarté
   */
  template <typename E> void post(E e, Phase p = Phase::Late) {
    (p == Phase::Early ? postEarly<E> : postLate<E>) (std::move(e));
  }

  /**
   * @brief Émet immédiatement un événement sur la phase Early
   * @tparam E Type de l'événement
   * @param e Instance de l'événement
   * @note Livraison synchrone, éviter si possible (risque de réentrance)
   * @note Actuellement inutilisé, préférer postEarly()
   */
  template <typename E> void emitEarly(const E& e) {
    early_.emit<E>(e);
  }

  /**
   * @brief Émet immédiatement un événement sur la phase Late
   * @tparam E Type de l'événement
   * @param e Instance de l'événement
   * @note Livraison synchrone, éviter si possible (risque de réentrance)
   * @note Actuellement inutilisé, préférer postLate()
   */
  template <typename E> void emitLate(const E& e) {
    late_.emit<E>(e);
  }

  // Pompage --------------------------------------------------------------------

  /**
   * @brief Vide la file d'événements Early (input)
   * @param maxPerFrame Nombre maximum d'événements à traiter
   * @post Jusqu'à maxPerFrame événements ont été livrés
   * @note À appeler dans la boucle principale (avant pumpLate)
   */
  void pumpEarly(std::size_t maxPerFrame = 1000);

  /**
   * @brief Vide la file d'événements Late (scène/UI)
   * @param maxPerFrame Nombre maximum d'événements à traiter
   * @post Jusqu'à maxPerFrame événements ont été livrés
   * @note À appeler dans la boucle principale (après pumpEarly)
   */
  void pumpLate(std::size_t maxPerFrame = 1000);

  // Accès au bus si besoin spécifique -----------------------------------------

  /**
   * @brief Accède au bus Early (rarement nécessaire)
   * @return Référence au EventBus Early
   * @note Actuellement inutilisé, conservé pour flexibilité future
   */
  EventBus& earlyBus() {
    return early_;
  }

  /**
   * @brief Accède au bus Late (rarement nécessaire)
   * @return Référence au EventBus Late
   * @note Actuellement inutilisé, conservé pour flexibilité future
   */
  EventBus& lateBus() {
    return late_;
  }
};

} // namespace core