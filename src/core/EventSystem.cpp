#include "core/EventSystem.h"

namespace core {

void EventSystem::pumpEarly(std::size_t maxPerFrame) {
  early_.pump(maxPerFrame);
}

void EventSystem::pumpLate(std::size_t maxPerFrame) {
  late_.pump(maxPerFrame);
}

} // namespace core