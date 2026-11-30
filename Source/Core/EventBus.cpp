#include "EventBus.h"

namespace acna
{
void EventBus::clear() noexcept
{
    readIndex.store (0, std::memory_order_relaxed);
    writeIndex.store (0, std::memory_order_relaxed);
    dropped.store (0, std::memory_order_relaxed);
}

bool EventBus::push (const TimedEvent& event) noexcept
{
    const auto w = writeIndex.load (std::memory_order_relaxed);
    const auto r = readIndex.load (std::memory_order_acquire);
    const auto next = (w + 1) % kCapacity;

    if (next == r)
    {
        dropped.fetch_add (1, std::memory_order_relaxed);
        return false;
    }

    buffer[w] = event;
    writeIndex.store (next, std::memory_order_release);
    return true;
}

bool EventBus::pop (TimedEvent& event) noexcept
{
    const auto r = readIndex.load (std::memory_order_relaxed);
    if (r == writeIndex.load (std::memory_order_acquire))
        return false;

    event = buffer[r];
    readIndex.store ((r + 1) % kCapacity, std::memory_order_release);
    return true;
}

int EventBus::getNumReady() const noexcept
{
    const auto w = writeIndex.load (std::memory_order_acquire);
    const auto r = readIndex.load (std::memory_order_acquire);
    return (int) ((w + kCapacity - r) % kCapacity);
}
} // namespace acna
