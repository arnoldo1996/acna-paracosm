#include "PitchBus.h"

namespace acna
{
void PitchBus::reset() noexcept
{
    for (auto& s : slots)
    {
        s.midiNote.store (60, std::memory_order_relaxed);
        s.velocity.store (0.0f, std::memory_order_relaxed);
        s.bend.store (0.0f, std::memory_order_relaxed);
        s.pressure.store (0.0f, std::memory_order_relaxed);
        s.timbre.store (0.5f, std::memory_order_relaxed);
        s.gate.store (false, std::memory_order_relaxed);
        s.active.store (false, std::memory_order_relaxed);
    }
    bendNormalised.store (0.0f, std::memory_order_relaxed);
    upperBendRange.store (2.0f, std::memory_order_relaxed);
}

void PitchBus::setVoice (int slot, int midiNote, float velocity, bool gate) noexcept
{
    if (slot < 0 || slot >= kSlots)
        return;

    auto& s = slots[slot];
    s.midiNote.store (midiNote, std::memory_order_relaxed);
    s.velocity.store (velocity, std::memory_order_relaxed);
    s.bend.store (0.0f, std::memory_order_relaxed);
    s.pressure.store (0.0f, std::memory_order_relaxed);
    s.timbre.store (0.5f, std::memory_order_relaxed);
    s.gate.store (gate, std::memory_order_relaxed);
    s.active.store (true, std::memory_order_release);
}

void PitchBus::setGate (int slot, bool gate) noexcept
{
    if (slot < 0 || slot >= kSlots)
        return;
    slots[slot].gate.store (gate, std::memory_order_relaxed);
}

void PitchBus::setVelocity (int slot, float velocity) noexcept
{
    if (slot < 0 || slot >= kSlots)
        return;
    slots[slot].velocity.store (velocity, std::memory_order_relaxed);
}

void PitchBus::setSlotBend (int slot, float bend) noexcept
{
    if (slot < 0 || slot >= kSlots)
        return;

    slots[slot].bend.store (bend < -1.0f ? -1.0f : (bend > 1.0f ? 1.0f : bend),
                            std::memory_order_relaxed);
}

void PitchBus::setSlotPressure (int slot, float pressure) noexcept
{
    if (slot < 0 || slot >= kSlots)
        return;
    slots[slot].pressure.store (pressure < 0.0f ? 0.0f : (pressure > 1.0f ? 1.0f : pressure),
                                std::memory_order_relaxed);
}

void PitchBus::setSlotTimbre (int slot, float timbre) noexcept
{
    if (slot < 0 || slot >= kSlots)
        return;
    slots[slot].timbre.store (timbre < 0.0f ? 0.0f : (timbre > 1.0f ? 1.0f : timbre),
                              std::memory_order_relaxed);
}

PitchBus::Slot PitchBus::getSlot (int slot) const noexcept
{
    Slot result;
    if (slot < 0 || slot >= kSlots)
        return result;

    const auto& s = slots[slot];
    result.midiNote = s.midiNote.load (std::memory_order_relaxed);
    result.velocity = s.velocity.load (std::memory_order_relaxed);
    result.bendNormalised = s.bend.load (std::memory_order_relaxed);
    result.pressure = s.pressure.load (std::memory_order_relaxed);
    result.timbre = s.timbre.load (std::memory_order_relaxed);
    result.gate = s.gate.load (std::memory_order_acquire);
    result.active = s.active.load (std::memory_order_acquire);
    return result;
}

int PitchBus::getNumActiveSlots() const noexcept
{
    int count = 0;
    for (const auto& s : slots)
        if (s.active.load (std::memory_order_acquire))
            ++count;
    return count;
}

void PitchBus::setBendNormalised (float bend) noexcept
{
    bendNormalised.store (bend < -1.0f ? -1.0f : (bend > 1.0f ? 1.0f : bend), std::memory_order_relaxed);
}

void PitchBus::setUpperBendRange (float semitones) noexcept
{
    upperBendRange.store (semitones < 0.0f ? 0.0f : (semitones > 24.0f ? 24.0f : semitones),
                          std::memory_order_relaxed);
}
} // namespace acna
