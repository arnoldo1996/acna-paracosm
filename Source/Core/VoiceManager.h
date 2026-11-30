#pragma once

#include "Core/Constants.h"
#include "Core/PitchBus.h"
#include "Core/RoutingTable.h"
#include "Core/Voice.h"
#include "Core/VoiceSettings.h"

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>

namespace acna
{
/**
    Voice allocation, mono/legato behaviour and the sub-focus pointer.

    SUBCORE is rendered by at most one voice at a time (the last note that
    took sub focus), which gives a musical mono low end while the upper
    engines remain polyphonic.
*/
class VoiceManager
{
public:
    enum Mode { Poly = 0, Mono = 1, Legato = 2 };

    static constexpr int kHeldNoteCapacity = 16;

    void prepare (double sampleRate, int maximumBlockSize);
    void reset();

    void setMode (int newMode) noexcept { mode = newMode; }
    int getMode() const noexcept { return mode; }

    void setPitchBendNormalised (float bend) noexcept;
    void setChannelBend (int channel, float bend) noexcept;
    void setChannelPressure (int channel, float pressure) noexcept;
    void setChannelTimbre (int channel, float timbre) noexcept;
    void setUpperBendRange (float semitones) noexcept;
    void setSustain (bool pedalDown);

    void noteOn (int midiNote, float velocity, int channel = 1);
    void noteOff (int midiNote, int channel = 1);
    void allNotesOff();

    void render (juce::AudioBuffer<float>& output, int startSample, int numSamples);

    void updateSettings (const VoiceSettings& newSettings) { settings = newSettings; }
    const VoiceSettings& getSettings() const noexcept { return settings; }
    void setRouting (const RoutingTable& newRouting) { routing = newRouting; }

    PitchBus& getPitchBus() noexcept { return pitchBus; }
    const PitchBus& getPitchBus() const noexcept { return pitchBus; }

    int getActiveVoiceCount() const noexcept;
    int getSubVoiceIndex() const noexcept { return subVoiceIndex; }
    int getVoiceNote (int index) const noexcept;
    bool isVoiceActive (int index) const noexcept;

private:
    int findFreeVoice() const;
    int stealVoice();
    int findVoiceForNote (int midiNote, int channel) const;
    void focusSubOn (int voiceIndex);
    void pushHeldNote (int midiNote);
    void removeHeldNote (int midiNote);
    int getLastHeldNote() const;

    std::array<Voice, kMaxVoices> voices;
    PitchBus pitchBus;
    VoiceSettings settings;
    RoutingTable routing;

    int mode = Poly;
    int subVoiceIndex = -1;
    juce::uint64 orderCounter = 0;

    int heldNotes[kHeldNoteCapacity] {};
    int numHeldNotes = 0;
    std::array<int, kMaxVoices> voiceChannel {};
    bool sustainPedal = false;
    std::array<bool, kMaxVoices> sustained {};
};
} // namespace acna
