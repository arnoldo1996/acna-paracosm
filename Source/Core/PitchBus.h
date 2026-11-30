#pragma once

#include <atomic>

namespace acna
{
/**
    Central musical-intent distributor.

    Every active voice has a slot. Engines and SUBCORE read the same intent
    (note, velocity, gate, bend) instead of trying to infer pitch from audio.
    Values are atomic so the UI / offline tools can inspect the bus safely.
*/
class PitchBus
{
public:
    static constexpr int kSlots = 16;

    struct Slot
    {
        int midiNote = 60;
        float velocity = 0.0f;
        float bendNormalised = 0.0f;
        float pressure = 0.0f;
        float timbre = 0.5f;
        bool gate = false;
        bool active = false;
    };

    void reset() noexcept;

    void setVoice (int slot, int midiNote, float velocity, bool gate) noexcept;
    void setGate (int slot, bool gate) noexcept;
    void setVelocity (int slot, float velocity) noexcept;
    void setSlotBend (int slot, float bend) noexcept;
    void setSlotPressure (int slot, float pressure) noexcept;
    void setSlotTimbre (int slot, float timbre) noexcept;
    Slot getSlot (int slot) const noexcept;
    int getNumActiveSlots() const noexcept;

    /** Normalised -1..1. Consumers scale by their own bend range. */
    void setBendNormalised (float bend) noexcept;
    float getBendNormalised() const noexcept { return bendNormalised.load (std::memory_order_relaxed); }

    void setUpperBendRange (float semitones) noexcept;
    float getUpperBendRange() const noexcept { return upperBendRange.load (std::memory_order_relaxed); }

private:
    struct SlotData
    {
        std::atomic<int> midiNote { 60 };
        std::atomic<float> velocity { 0.0f };
        std::atomic<float> bend { 0.0f };
        std::atomic<float> pressure { 0.0f };
        std::atomic<float> timbre { 0.5f };
        std::atomic<bool> gate { false };
        std::atomic<bool> active { false };
    };

    SlotData slots[kSlots];
    std::atomic<float> bendNormalised { 0.0f };
    std::atomic<float> upperBendRange { 2.0f };
};
} // namespace acna
