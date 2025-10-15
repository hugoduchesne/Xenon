#include "core/EventBus.h"

#include "ofLog.h"

namespace core {

void EventBus::Connection::disconnect() {
  if (bus && id) {
    bus->unsubscribe(type, id);
    bus = nullptr;
    id = 0;
  }
}

void EventBus::pump(std::size_t maxPerFrame) {
  std::size_t n = 0;

  for (; n < maxPerFrame; ++n) {
    std::function<void()> job;
    {
      std::lock_guard<std::mutex> lock(qmtx_);
      if (queue_.empty())
        break;
      job = std::move(queue_.front());
      queue_.pop();
    }
    job(); // notifie les abonnés du type concerné
  }
}

void EventBus::unsubscribe(std::type_index type, std::size_t id) {
  auto it = subs_.find(type);
  if (it == subs_.end())
    return;
  auto& slots = it->second;
  slots.erase(std::remove_if(slots.begin(), slots.end(), [id](const Slot& s) { return s.id == id; }),
              slots.end());
}

} // namespace core