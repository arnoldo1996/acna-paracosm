#include "VoiceManager.h"

#include <algorithm>

namespace acna
{
void VoiceManager::prepare (double sampleRate, int maximumBlockSize)
{
    pitchBus.reset();

    routing.clear();
    const NodeId engines[] = { NodeId::Abyss, NodeId::Fracture, NodeId::Mutant,
                               NodeId::Parasite, NodeId::Void, NodeId::Subcore };
    for (auto node : engines)
    {
        auto& edge = routing.edges[routing.count++];
        edge.from = (int) node;
        edge.to = (int) NodeId::Output;
        edge.kind = (int) ConnectionKind::Audio;
        edge.gain = 1.0f;
    }

    for (int i = 0; i < kMaxVoices; ++i)
        voices[(size_t) i].prepare (sampleRate, maximumBlockSize, i, &pitchBus);

    reset();
}

void VoiceManager::reset()
{
    for (auto& v : voices)
        v.reset();

    pitchBus.reset();
    subVoiceIndex = -1;
    orderCounter = 0;
    numHeldNotes = 0;
    sustainPedal = false;
    sustained.fill (false);
    voiceChannel.fill (1);
}

void VoiceManager::setPitchBendNormalised (float bend) noexcept
{
    pitchBus.setBendNormalised (bend);
}

void VoiceManager::setChannelBend (int channel, float bend) noexcept
{
    if (channel <= 1)
    {
        pitchBus.setBendNormalised (bend);
        return;
    }

    for (int i = 0; i < kMaxVoices; ++i)
        if (voices[(size_t) i].isActive() && voiceChannel[(size_t) i] == channel)
            pitchBus.setSlotBend (i, bend);
}

void VoiceManager::setChannelPressure (int channel, float pressure) noexcept
{
    for (int i = 0; i < kMaxVoices; ++i)
        if (voices[(size_t) i].isActive()
            && (channel <= 1 || voiceChannel[(size_t) i] == channel))
            pitchBus.setSlotPressure (i, pressure);
}

void VoiceManager::setChannelTimbre (int channel, float timbre) noexcept
{
    for (int i = 0; i < kMaxVoices; ++i)
        if (voices[(size_t) i].isActive()
            && (channel <= 1 || voiceChannel[(size_t) i] == channel))
            pitchBus.setSlotTimbre (i, timbre);
}

void VoiceManager::setUpperBendRange (float semitones) noexcept
{
    pitchBus.setUpperBendRange (semitones);
}

void VoiceManager::setSustain (bool pedalDown)
{
    sustainPedal = pedalDown;

    if (sustainPedal)
        return;

    for (int i = 0; i < kMaxVoices; ++i)
    {
        if (sustained[(size_t) i])
        {
            sustained[(size_t) i] = false;
            if (voices[(size_t) i].isActive())
                voices[(size_t) i].release();
        }
    }
}

int VoiceManager::findFreeVoice() const
{
    for (int i = 0; i < kMaxVoices; ++i)
        if (! voices[(size_t) i].isActive())
            return i;
    return -1;
}

int VoiceManager::stealVoice()
{
    int best = 0;
    juce::uint64 oldest = voices[0].getStartOrder();

    for (int i = 1; i < kMaxVoices; ++i)
    {
        const auto order = voices[(size_t) i].getStartOrder();
        if (order < oldest)
        {
            oldest = order;
            best = i;
        }
    }

    voices[(size_t) best].kill();
    return best;
}

int VoiceManager::findVoiceForNote (int midiNote, int channel) const
{
    for (int i = 0; i < kMaxVoices; ++i)
        if (voices[(size_t) i].isActive() && voices[(size_t) i].isGateOpen()
            && voices[(size_t) i].getNote() == midiNote
            && (channel <= 1 || voiceChannel[(size_t) i] == channel))
            return i;
    return -1;
}

void VoiceManager::focusSubOn (int voiceIndex)
{
    if (subVoiceIndex == voiceIndex)
        return;

    if (subVoiceIndex >= 0 && subVoiceIndex < kMaxVoices)
        voices[(size_t) subVoiceIndex].releaseSub();

    subVoiceIndex = voiceIndex;
}

void VoiceManager::pushHeldNote (int midiNote)
{
    removeHeldNote (midiNote);
    if (numHeldNotes >= kHeldNoteCapacity)
    {
        std::move (heldNotes + 1, heldNotes + kHeldNoteCapacity, heldNotes);
        --numHeldNotes;
    }
    heldNotes[numHeldNotes++] = midiNote;
}

void VoiceManager::removeHeldNote (int midiNote)
{
    for (int i = 0; i < numHeldNotes; ++i)
    {
        if (heldNotes[i] == midiNote)
        {
            std::move (heldNotes + i + 1, heldNotes + numHeldNotes, heldNotes + i);
            --numHeldNotes;
            return;
        }
    }
}

int VoiceManager::getLastHeldNote() const
{
    return numHeldNotes > 0 ? heldNotes[numHeldNotes - 1] : -1;
}

void VoiceManager::noteOn (int midiNote, float velocity, int channel)
{
    midiNote = std::clamp (midiNote, 0, 127);
    velocity = std::clamp (velocity, 0.0f, 1.0f);
    channel = std::clamp (channel, 1, 16);

    if (mode != Poly)
    {
        pushHeldNote (midiNote);

        const bool active = voices[0].isActive();
        const bool legato = (mode == Legato) && active;

        pitchBus.setVoice (0, midiNote, velocity, true);
        focusSubOn (0);
        sustained[0] = false;

        voices[0].start (midiNote, velocity, legato, settings);
        voices[0].setStartOrder (++orderCounter);
        return;
    }

    int index = findVoiceForNote (midiNote, channel);

    if (index < 0)
        index = findFreeVoice();

    if (index < 0)
        index = stealVoice();

    auto& voice = voices[(size_t) index];

    // A reused voice needs a reset if it was fully idle or stolen.
    if (! voice.isActive())
        voice.reset();

    sustained[(size_t) index] = false;
    voiceChannel[(size_t) index] = channel;
    pitchBus.setVoice (index, midiNote, velocity, true);
    focusSubOn (index);

    voice.start (midiNote, velocity, false, settings);
    voice.setStartOrder (++orderCounter);
}

void VoiceManager::noteOff (int midiNote, int channel)
{
    channel = std::clamp (channel, 1, 16);

    if (mode != Poly)
    {
        removeHeldNote (midiNote);

        if (voices[0].isActive() && voices[0].getNote() == midiNote)
        {
            if (sustainPedal)
            {
                sustained[0] = true;
                return;
            }

            const int remaining = getLastHeldNote();

            if (remaining >= 0)
            {
                // Re-trigger the most recent still-held key.
                const bool legato = (mode == Legato);
                pitchBus.setVoice (0, remaining, 1.0f, true);
                voices[0].start (remaining, 1.0f, legato, settings);
                voices[0].setStartOrder (++orderCounter);
            }
            else
            {
                voices[0].release();
            }
        }
        return;
    }

    for (int i = 0; i < kMaxVoices; ++i)
    {
        auto& v = voices[(size_t) i];
        if (v.isActive() && v.getNote() == midiNote
            && (channel <= 1 || voiceChannel[(size_t) i] == channel))
        {
            if (sustainPedal)
                sustained[(size_t) i] = true;
            else
                v.release();
        }
    }
}

void VoiceManager::allNotesOff()
{
    for (auto& v : voices)
        v.kill();

    pitchBus.reset();
    subVoiceIndex = -1;
    numHeldNotes = 0;
    sustainPedal = false;
    sustained.fill (false);
    voiceChannel.fill (1);
}

void VoiceManager::render (juce::AudioBuffer<float>& output, int startSample, int numSamples)
{
    for (int i = 0; i < kMaxVoices; ++i)
    {
        auto& v = voices[(size_t) i];
        if (v.isActive())
            v.render (output, startSample, numSamples, settings, routing, i == subVoiceIndex);
    }
}

int VoiceManager::getActiveVoiceCount() const noexcept
{
    int count = 0;
    for (const auto& v : voices)
        if (v.isActive())
            ++count;
    return count;
}

int VoiceManager::getVoiceNote (int index) const noexcept
{
    if (index < 0 || index >= kMaxVoices)
        return -1;
    return voices[(size_t) index].getNote();
}

bool VoiceManager::isVoiceActive (int index) const noexcept
{
    if (index < 0 || index >= kMaxVoices)
        return false;
    return voices[(size_t) index].isActive();
}
} // namespace acna
