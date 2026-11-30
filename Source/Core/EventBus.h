#pragma once

#include <atomic>

namespace acna
{
struct TimedEvent
{
    enum class Type
    {
        NoteOn,
        NoteOff,
        PitchBend,
        PitchBendRange,
        ChannelPressure,
        Timbre,
        Sustain,
        AllNotesOff
    };

    Type type = Type::NoteOn;
    int sampleOffset = 0;
    int note = 60;
    int channel = 1;
    float value = 0.0f; // velocity for note-on, normalised -1..1 for bend
};

/**
    Single-producer / single-consumer lock-free event ring.

    The host MIDI callback (or an offline driver) is the producer and the
    audio render loop is the consumer. The ring drops events rather than
    allocating if it ever fills, and counts the drops.
*/
class EventBus
{
public:
    static constexpr int kCapacity = 512;

    EventBus() = default;

    void clear() noexcept;
    bool push (const TimedEvent& event) noexcept;
    bool pop (TimedEvent& event) noexcept;

    int getNumReady() const noexcept;
    unsigned int getDroppedCount() const noexcept { return dropped.load (std::memory_order_relaxed); }

private:
    TimedEvent buffer[kCapacity];
    std::atomic<unsigned int> writeIndex { 0 };
    std::atomic<unsigned int> readIndex { 0 };
    std::atomic<unsigned int> dropped { 0 };
};
} // namespace acna
