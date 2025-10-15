/**
 * @file EventBus.h
 * @brief Bus d'événements typé avec gestion RAII des abonnements
 * @date 2025-01-12
 */

#pragma once

#include <algorithm>
#include <functional>
#include <memory>
#include <mutex>
#include <queue>
#include <typeindex>
#include <unordered_map>
#include <vector>

namespace core {

/**
 * @class EventBus
 * @brief Bus d'événements thread-safe avec type-erasure
 *
 * @details Permet de publier/souscrire à des événements C++ typés.
 * Les abonnements sont gérés via Connection (RAII). La livraison peut
 * être immédiate (emit) ou différée (post + pump).
 *
 * @complexity emit() : O(n) avec n = nombre d'abonnés au type d'événement
 * @complexity pump() : O(m) avec m = taille de la queue
 */
class EventBus {
  struct Slot {
    std::size_t id;
    std::function<void(const void*)> fn; // handler type-erased
  };

  using Slots = std::vector<Slot>;

  std::unordered_map<std::type_index, Slots> subs_;
  std::size_t nextId_ = 1;

  // File d'events en attente (permet post() depuis d'autres threads)
  std::queue<std::function<void()>> queue_;
  std::mutex qmtx_;

public:
  /**
   * @struct Connection
   * @brief Gestion RAII d'un abonnement événementiel
   *
   * @details Se désabonne automatiquement à la destruction.
   * Non copiable, déplaçable uniquement.
   */
  struct Connection {
    EventBus* bus = nullptr;
    std::type_index type{typeid(void)};
    std::size_t id = 0;

    /**
     * @brief Désabonne manuellement cette connection
     * @post bus == nullptr et id == 0
     * @note Peut être appelé plusieurs fois sans danger (idempotent)
     */
    void disconnect();

    /**
     * @brief Construit une connection vide (inactive)
     * @post bus == nullptr, id == 0
     */
    Connection() = default;

    /**
     * @brief Construit une connection active
     * @param b Pointeur vers le bus (non-null)
     * @param t Type de l'événement souscrit
     * @param i Identifiant unique de l'abonnement
     * @pre b != nullptr
     * @post bus == b, type == t, id == i
     */
    Connection(EventBus* b, std::type_index t, std::size_t i) : bus(b), type(t), id(i) {}

    /**
     * @brief Constructeur de copie supprimé (non copiable)
     * @note Une connection ne peut pas être copiée (sémantique RAII exclusive)
     */
    Connection(const Connection&) = delete;

    /**
     * @brief Opérateur d'affectation de copie supprimé (non copiable)
     * @note Une connection ne peut pas être copiée (sémantique RAII exclusive)
     */
    Connection& operator=(const Connection&) = delete;

    /**
     * @brief Constructeur de déplacement
     * @param o Connection source (sera invalidée)
     * @post o.bus == nullptr, o.id == 0
     * @note Transfère la propriété de l'abonnement
     */
    Connection(Connection&& o) noexcept : bus(o.bus), type(o.type), id(o.id) {
      o.bus = nullptr;
      o.id = 0;
    }

    /**
     * @brief Opérateur d'affectation de déplacement
     * @param o Connection source (sera invalidée)
     * @return Référence vers *this
     * @post o.bus == nullptr, o.id == 0
     * @note Se désabonne de l'ancienne connection avant de transférer la nouvelle
     */
    Connection& operator=(Connection&& o) noexcept {
      if (this != &o) {
        disconnect();
        bus = o.bus;
        type = o.type;
        id = o.id;
        o.bus = nullptr;
        o.id = 0;
      }
      return *this;
    }

    /**
     * @brief Destructeur (RAII : se désabonne automatiquement)
     * @post L'abonnement est retiré du bus si actif
     * @note Appelle disconnect() automatiquement
     */
    ~Connection() {
      disconnect();
    }
  };

  /**
   * @brief Souscrit à un type d'événement E
   * @tparam E Type de l'événement (struct C++)
   * @param handler Callback appelé lors de l'émission de E
   * @return Connection RAII (se désabonne automatiquement à la destruction)
   * @post handler sera appelé pour chaque emit<E>() ou pump() ultérieur
   */
  template <typename E> Connection subscribe(std::function<void(const E&)> handler) {
    auto& slots = subs_[std::type_index(typeid(E))];
    std::size_t id = nextId_++;
    slots.push_back(Slot{id, [h = std::move(handler)](const void* ev) { h(*static_cast<const E*>(ev)); }});
    return Connection{this, std::type_index(typeid(E)), id};
  }

  /**
   * @brief Livraison immédiate (synchrone) de l'événement
   * @tparam E Type de l'événement
   * @param e Instance de l'événement à émettre
   * @complexity O(n) avec n = nombre d'abonnés au type E
   * @note Rarement nécessaire, préférer post() pour éviter les réentrances
   */
  template <typename E> void emit(const E& e) {
    auto it = subs_.find(std::type_index(typeid(E)));
    if (it == subs_.end()) {
      // ofLog() << "[EventBus] emit: no subscribers for event type";
      return;
    }
    // Snapshot pour éviter invalidation si des handlers se désabonnent pendant l'itération
    auto slots = it->second;
    // ofLog() << "[EventBus] emit: dispatching to " << slots.size() << " subscribers";
    for (auto& s : slots)
      s.fn(&e);
  }

  /**
   * @brief Post asynchrone (met en file d'attente)
   * @tparam E Type de l'événement
   * @param e Instance de l'événement (déplacée)
   * @post L'événement sera livré lors du prochain pump()
   * @note Thread-safe : peut être appelé depuis n'importe quel thread
   */
  template <typename E> void post(E e) {
    std::lock_guard<std::mutex> lock(qmtx_);
    queue_.push([this, ev = std::make_shared<E>(std::move(e))]() { this->emit<E>(*ev); });
  }

  /**
   * @brief Vide la file et notifie les abonnés
   * @param maxPerFrame Nombre maximum d'événements à traiter par appel
   * @post Jusqu'à maxPerFrame événements ont été livrés
   * @note À appeler dans la boucle principale (main thread)
   */
  void pump(std::size_t maxPerFrame = 1000);

  /**
   * @brief Désabonne un handler (utilisé par Connection::disconnect)
   * @param type Type de l'événement
   * @param id Identifiant unique de l'abonnement
   * @complexity O(n) avec n = nombre d'abonnés au type
   */
  void unsubscribe(std::type_index type, std::size_t id);
};

} // namespace core