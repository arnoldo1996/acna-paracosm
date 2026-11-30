#include "Core/AudioGraph.h"
#include "Core/EventBus.h"
#include "Core/PitchBus.h"
#include "Core/PresetManager.h"
#include "Core/StateManager.h"
#include "Core/VoiceManager.h"
#include "DSP/Envelope.h"
#include "DSP/Wavetable.h"
#include "Engines/MutantEngine.h"
#include "Engines/ParasiteEngine.h"
#include "Engines/VoidEngine.h"
#include "Modulation/LFO.h"
#include "Modulation/MSEG.h"
#include "Modulation/RandomMod.h"
#include "Plugin/ParameterIDs.h"
#include "Plugin/ParameterLayout.h"
#include "Plugin/PluginProcessor.h"
#include "UI/Views.h"
#include "Regenesis/Harvest.h"
#include "Regenesis/Dissect.h"
#include "Regenesis/Phantom.h"
#include "Regenesis/Rebirth.h"
#include "Regenesis/Reconstruct.h"
#include "Regenesis/Shard.h"
#include "Subcore/SubVoice.h"
#include "TestHostProcessor.h"

#include <cmath>
#include <iostream>
#include <juce_audio_processors/juce_audio_processors.h>

namespace acna
{
namespace
{
bool allFinite (const juce::AudioBuffer<float>& buffer)
{
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            if (! std::isfinite (buffer.getSample (ch, i)))
                return false;
    return true;
}

float peakOf (const juce::AudioBuffer<float>& buffer)
{
    float peak = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            peak = juce::jmax (peak, std::abs (buffer.getSample (ch, i)));
    return peak;
}

juce::Component* findComponentById (juce::Component& root, const juce::String& id)
{
    if (root.getComponentID() == id)
        return &root;
    for (int i = 0; i < root.getNumChildComponents(); ++i)
        if (auto* found = findComponentById (*root.getChildComponent (i), id))
            return found;
    return nullptr;
}
} // namespace

class EventBusTests final : public juce::UnitTest
{
public:
    EventBusTests() : juce::UnitTest ("EventBus", "PARACOSM") {}

    void runTest() override
    {
        beginTest ("FIFO ordering");
        {
            EventBus bus;
            for (int i = 0; i < 8; ++i)
            {
                TimedEvent e;
                e.type = TimedEvent::Type::NoteOn;
                e.note = 30 + i;
                bus.push (e);
            }

            expectEquals (bus.getNumReady(), 8);

            for (int i = 0; i < 8; ++i)
            {
                TimedEvent e;
                expect (bus.pop (e));
                expectEquals (e.note, 30 + i);
            }

            TimedEvent empty;
            expect (! bus.pop (empty));
        }

        beginTest ("Overflow is bounded and counted");
        {
            EventBus bus;
            for (int i = 0; i < EventBus::kCapacity + 64; ++i)
            {
                TimedEvent e;
                e.type = TimedEvent::Type::NoteOn;
                e.note = i % 128;
                bus.push (e);
            }

            expect (bus.getNumReady() <= EventBus::kCapacity - 1);
            expect (bus.getDroppedCount() > 0);
        }
    }
};

class PitchBusTests final : public juce::UnitTest
{
public:
    PitchBusTests() : juce::UnitTest ("PitchBus", "PARACOSM") {}

    void runTest() override
    {
        beginTest ("Slots carry note, velocity and gate");
        PitchBus bus;
        bus.reset();
        bus.setVoice (2, 41, 0.75f, true);

        const auto slot = bus.getSlot (2);
        expectEquals (slot.midiNote, 41);
        expectWithinAbsoluteError (slot.velocity, 0.75f, 0.0001f);
        expect (slot.gate);
        expect (slot.active);
        expectEquals (bus.getNumActiveSlots(), 1);

        bus.setGate (2, false);
        expect (! bus.getSlot (2).gate);

        beginTest ("Bend is clamped");
        bus.setBendNormalised (2.0f);
        expectWithinAbsoluteError (bus.getBendNormalised(), 1.0f, 0.0001f);
        bus.setBendNormalised (-2.0f);
        expectWithinAbsoluteError (bus.getBendNormalised(), -1.0f, 0.0001f);

        beginTest ("Upper bend range is clamped");
        bus.setUpperBendRange (12.0f);
        expectWithinAbsoluteError (bus.getUpperBendRange(), 12.0f, 0.001f);
        bus.setUpperBendRange (48.0f);
        expectWithinAbsoluteError (bus.getUpperBendRange(), 24.0f, 0.001f);
    }
};

class WavetableTests final : public juce::UnitTest
{
public:
    WavetableTests() : juce::UnitTest ("Wavetable", "PARACOSM") {}

    void runTest() override
    {
        beginTest ("Factory table is valid and bounded");
        const auto table = Wavetable::createFactory (16);
        expect (table.isValid());
        expectEquals (table.getNumFrames(), 16);

        float peak = 0.0f;
        for (int f = 0; f < 16; ++f)
        {
            expect (table.getFrameData (f) != nullptr);
            for (int i = 0; i < 512; ++i)
            {
                const float phase = (float) i / 512.0f;
                const float s = table.sample ((float) f / 15.0f, phase);
                expect (std::isfinite (s));
                peak = juce::jmax (peak, std::abs (s));
            }
        }

        expect (peak > 0.5f);
        expect (peak < 2.0f);
    }
};

class AudioGraphTests final : public juce::UnitTest
{
public:
    AudioGraphTests() : juce::UnitTest ("AudioGraph", "PARACOSM") {}

    void runTest() override
    {
        beginTest ("Default graph validates");
        AudioGraph graph;
        std::string error;
        expect (graph.validate (&error));
        expect (! graph.getRenderOrder (&error).empty());

        beginTest ("Duplicates are rejected");
        Connection duplicate { NodeId::Abyss, NodeId::Output, ConnectionKind::Audio, 1.0f, 0 };
        expect (! graph.addConnection (duplicate, &error));

        beginTest ("Audio-rate cycles are rejected");
        AudioGraph cycleGraph;
        cycleGraph.clear();
        expect (cycleGraph.addConnection ({ NodeId::Abyss, NodeId::Fracture, ConnectionKind::Audio, 1.0f, 0 }));
        expect (! cycleGraph.addConnection ({ NodeId::Fracture, NodeId::Abyss, ConnectionKind::Audio, 1.0f, 0 }, &error));

        beginTest ("Feedback requires delay and bounded gain");
        AudioGraph feedbackGraph;
        feedbackGraph.clear();
        expect (! feedbackGraph.addConnection ({ NodeId::Abyss, NodeId::Fracture, ConnectionKind::Feedback, 0.5f, 0 }));
        expect (feedbackGraph.addConnection ({ NodeId::Abyss, NodeId::Fracture, ConnectionKind::Feedback, 0.5f, 128 }));
        expect (! feedbackGraph.addConnection ({ NodeId::Abyss, NodeId::Output, ConnectionKind::Feedback, 0.99f, 64 }));
    }
};

class EnvelopeTests final : public juce::UnitTest
{
public:
    EnvelopeTests() : juce::UnitTest ("Envelope", "PARACOSM") {}

    void runTest() override
    {
        beginTest ("Attack, sustain and release");
        AdsrEnvelope env;
        env.prepare (48000.0);
        env.setParameters (0.01f, 0.02f, 0.6f, 0.05f);
        env.noteOn();

        float peak = 0.0f;
        for (int i = 0; i < 2400; ++i)
            peak = juce::jmax (peak, env.next());

        expect (peak > 0.9f);
        expect (env.isActive());

        for (int i = 0; i < 4800; ++i)
            env.next();

        expectWithinAbsoluteError (env.getLevel(), 0.6f, 0.05f);

        env.noteOff();
        for (int i = 0; i < 9600; ++i)
            env.next();

        expect (! env.isActive());
        expectWithinAbsoluteError (env.getLevel(), 0.0f, 0.001f);
    }
};

class SubVoiceTests final : public juce::UnitTest
{
public:
    SubVoiceTests() : juce::UnitTest ("SubVoice", "PARACOSM") {}

    void runTest() override
    {
        beginTest ("Renders a stable, audible mono signal");
        SubVoice sub;
        sub.prepare (48000.0);
        sub.setEnvelope (0.001f, 0.1f, 0.9f, 0.1f);
        sub.setWaveform (0);
        sub.setOctave (-1);
        sub.noteOn (40, 1.0f, false);

        juce::AudioBuffer<float> mono (1, 512);
        float peak = 0.0f;
        bool finite = true;

        for (int block = 0; block < 40; ++block)
        {
            sub.render (mono.getWritePointer (0), mono.getNumSamples());
            for (int i = 0; i < mono.getNumSamples(); ++i)
            {
                finite = finite && std::isfinite (mono.getSample (0, i));
                peak = juce::jmax (peak, std::abs (mono.getSample (0, i)));
            }
        }

        expect (finite);
        expect (peak > 0.01f);
        expect (peak <= 1.01f);

        beginTest ("Glide moves gradually toward the target");
        SubVoice glide;
        glide.prepare (48000.0);
        glide.setEnvelope (0.001f, 0.1f, 1.0f, 0.1f);
        glide.setGlideSeconds (0.1f);
        glide.setOctave (0);
        glide.noteOn (40, 1.0f, false);
        glide.setTargetNote (52.0f);

        glide.render (mono.getWritePointer (0), 128);
        const float early = glide.getCurrentNote();
        expect (early > 40.0f);
        expect (early < 52.0f);

        for (int i = 0; i < 40; ++i)
            glide.render (mono.getWritePointer (0), 512);

        expect (glide.getCurrentNote() > early);
        expect (glide.getCurrentNote() <= 52.01f);

        beginTest ("Stereo sub path is finite and non-identical");
        SubVoice stereoSub;
        stereoSub.prepare (48000.0);
        stereoSub.setEnvelope (0.001f, 0.1f, 1.0f, 0.1f);
        stereoSub.setOctave (0);
        stereoSub.noteOn (40, 1.0f, false);

        juce::AudioBuffer<float> stereo (2, 512);
        stereo.clear();
        stereoSub.render (stereo.getWritePointer (0), stereo.getWritePointer (1), 512, true);
        expect (allFinite (stereo));
        float difference = 0.0f;
        for (int i = 0; i < 512; ++i)
            difference = juce::jmax (difference, std::abs (stereo.getSample (0, i) - stereo.getSample (1, i)));
        expect (difference > 0.0001f);
    }
};

class HarvestTests final : public juce::UnitTest
{
public:
    HarvestTests() : juce::UnitTest ("Harvest", "PARACOSM") {}

    void runTest() override
    {
        beginTest ("Capture writes a bounded buffer");
        Harvest harvest;
        harvest.prepare (48000.0, 2.0);
        harvest.beginCapture (0, 0.25);
        expect (harvest.isCapturing());

        juce::AudioBuffer<float> block (2, 512);
        int written = 0;
        for (int b = 0; b < 40; ++b)
        {
            for (int ch = 0; ch < 2; ++ch)
            {
                auto* data = block.getWritePointer (ch);
                for (int i = 0; i < 512; ++i)
                    data[i] = std::sin (0.01f * (float) (written + i + ch * 3));
            }
            harvest.pushBlock (block, 0, 512);
            written += 512;
        }

        expect (! harvest.isCapturing());
        expectEquals (harvest.getCapturedLength(), 12000);
        expect (harvest.hasMaterial());

        std::vector<float> left, right;
        int length = 0;
        harvest.copyTo (left, right, length);
        expectEquals (length, 12000);
        expectEquals ((int) left.size(), 12000);
        expect (std::isfinite (harvest.readSample (0, 500.0)));
        expect (harvest.computeContentHash() != 0);
    }
};

class ReconstructTests final : public juce::UnitTest
{
public:
    ReconstructTests() : juce::UnitTest ("Reconstruct", "PARACOSM") {}

    void runTest() override
    {
        beginTest ("Extracts a periodic wavetable from a sine capture");
        constexpr int length = 96000;
        std::vector<float> data ((size_t) length);
        for (int i = 0; i < length; ++i)
        {
            const float t = (float) i / 48000.0f;
            data[(size_t) i] = 0.7f * std::sin (2.0f * juce::MathConstants<float>::pi * 55.0f * t)
                               + 0.2f * std::sin (2.0f * juce::MathConstants<float>::pi * 110.0f * t);
        }

        const auto result = Reconstruct::extract (data.data(), data.data(), length, 48000.0, 55.0f, 8);
        expect (result.ok);
        expect (result.confidence > 0.5f);
        expectWithinAbsoluteError (result.detectedHz, 55.0f, 4.0f);
        expect (result.table.isValid());
        expectEquals (result.table.getNumFrames(), 8);

        const float* frame = result.table.getFrameData (0);
        expect (frame != nullptr);
        float peak = 0.0f;
        for (int i = 0; i < Wavetable::kSize; ++i)
        {
            expect (std::isfinite (frame[i]));
            peak = juce::jmax (peak, std::abs (frame[i]));
        }
        expect (peak > 0.5f);
        expect (peak <= 1.01f);
    }
};

class ShardTests final : public juce::UnitTest
{
public:
    ShardTests() : juce::UnitTest ("Shard", "PARACOSM") {}

    void runTest() override
    {
        beginTest ("Granular playback is finite and bounded");
        Harvest harvest;
        harvest.prepare (48000.0, 2.0);
        harvest.beginCapture (0, 1.0);

        juce::AudioBuffer<float> filler (2, 512);
        for (int b = 0; b < 100; ++b)
        {
            for (int i = 0; i < 512; ++i)
            {
                const float s = 0.4f * std::sin (0.03f * (float) (b * 512 + i));
                filler.setSample (0, i, s);
                filler.setSample (1, i, -s);
            }
            harvest.pushBlock (filler, 0, 512);
        }

        Shard shard;
        shard.prepare (48000.0);
        ShardSettings settings;
        settings.mix = 0.8f;
        settings.density = 40.0f;
        settings.scatter = 0.3f;
        settings.sizeMs = 60.0f;

        juce::AudioBuffer<float> out (2, 512);
        float peak = 0.0f;
        for (int b = 0; b < 100; ++b)
        {
            out.clear();
            shard.process (out, 0, 512, harvest, settings);
            expect (allFinite (out));
            peak = juce::jmax (peak, peakOf (out));
        }

        expect (peak > 0.001f);
        expect (peak < 4.0f);
    }
};

class PhantomTests final : public juce::UnitTest
{
public:
    PhantomTests() : juce::UnitTest ("Phantom", "PARACOSM") {}

    void runTest() override
    {
        beginTest ("Spectral freeze produces a bounded wet texture");
        Phantom phantom;
        phantom.prepare (48000.0);

        juce::AudioBuffer<float> block (2, 512);

        for (int b = 0; b < 12; ++b)
        {
            for (int i = 0; i < 512; ++i)
            {
                const float s = 0.5f * std::sin (2.0f * juce::MathConstants<float>::pi * 110.0f
                                                * (float) (b * 512 + i) / 48000.0f);
                block.setSample (0, i, s);
                block.setSample (1, i, s);
            }
            phantom.process (block, 0, 512, false, 0.0f);
        }

        expect (phantom.getNumPartials() > 0);

        float peak = 0.0f;
        for (int b = 0; b < 120; ++b)
        {
            block.clear();
            for (int i = 0; i < 512; ++i)
            {
                const float s = 0.5f * std::sin (2.0f * juce::MathConstants<float>::pi * 110.0f
                                                * (float) (b * 512 + i) / 48000.0f);
                block.setSample (0, i, s);
                block.setSample (1, i, s);
            }

            phantom.process (block, 0, 512, true, 0.8f);
            expect (allFinite (block));
            peak = juce::jmax (peak, peakOf (block));
        }

        expect (phantom.isFrozenSounding());
        expect (peak > 0.05f);
        expect (peak < 1.2f);
    }
};

class ModulationTests final : public juce::UnitTest
{
public:
    ModulationTests() : juce::UnitTest ("Modulation", "PARACOSM") {}

    void runTest() override
    {
        beginTest ("LFO is bipolar and bounded");
        Lfo lfo;
        lfo.prepare (48000.0);
        lfo.setShape (Lfo::Sine);
        lfo.setRate (8.0f);
        lfo.setDepth (1.0f);

        float minValue = 2.0f, maxValue = -2.0f;
        for (int i = 0; i < 400; ++i)
        {
            const float v = lfo.render (512);
            expect (std::isfinite (v));
            minValue = juce::jmin (minValue, v);
            maxValue = juce::jmax (maxValue, v);
        }
        expect (minValue < -0.9f);
        expect (maxValue > 0.9f);

        beginTest ("MSEG and random stay bounded");
        Mseg mseg;
        mseg.prepare (48000.0);
        mseg.setDepth (1.0f);
        for (int i = 0; i < 200; ++i)
        {
            const float v = mseg.render (512);
            expect (std::isfinite (v));
            expect (std::abs (v) <= 1.0001f);
        }

        RandomMod random;
        random.prepare (48000.0);
        random.setDepth (1.0f);
        random.setSmoothing (0.3f);
        for (int i = 0; i < 200; ++i)
        {
            const float v = random.render (512);
            expect (std::isfinite (v));
            expect (std::abs (v) <= 1.0001f);
        }
    }
};

class StateTests final : public juce::UnitTest
{
public:
    StateTests() : juce::UnitTest ("State", "PARACOSM") {}

    void runTest() override
    {
        beginTest ("Patch state round-trips through APVTS");
        TestHostProcessor host;
        if (auto* p = host.apvts.getParameter (param::abyssFrame))
            p->setValueNotifyingHost (0.72f);

        auto state = StateManager::createPatchState (host.apvts, "TEST PATCH");
        expect (state.isValid());
        expect (state.hasType (host.apvts.state.getType()));

        const auto code = state.getProperty ("dnaCode").toString();
        expect (code.startsWith ("ACNA-"));
        expect (state.getProperty ("patchName").toString() == "TEST PATCH");

        TestHostProcessor restored;
        expect (StateManager::applyPatchState (state, restored.apvts));

        if (auto* p = restored.apvts.getParameter (param::abyssFrame))
            expectWithinAbsoluteError (p->getValue(), 0.72f, 0.001f);

        beginTest ("DNA code is stable for identical parameters");
        const auto codeA = StateManager::computeDnaCode (host.apvts.copyState());
        const auto codeB = StateManager::computeDnaCode (host.apvts.copyState());
        expect (codeA == codeB);
    }
};

class VoiceManagerTests final : public juce::UnitTest
{
public:
    VoiceManagerTests() : juce::UnitTest ("VoiceManager", "PARACOSM") {}

    void runTest() override
    {
        beginTest ("Note on renders audio and note off releases the voice");
        static Wavetable table = Wavetable::createFactory (16);

        VoiceManager manager;
        manager.prepare (48000.0, 512);

        VoiceSettings settings;
        settings.factoryTable = &table;
        settings.abyssLevel = 0.6f;
        settings.fractureLevel = 0.2f;
        settings.subLevel = 0.4f;
        manager.updateSettings (settings);

        juce::AudioBuffer<float> out (2, 512);
        out.clear();

        manager.noteOn (40, 0.9f);
        expectEquals (manager.getActiveVoiceCount(), 1);

        float peak = 0.0f;
        for (int b = 0; b < 20; ++b)
        {
            out.clear();
            manager.render (out, 0, 512);
            expect (allFinite (out));
            peak = juce::jmax (peak, peakOf (out));
        }

        expect (peak > 0.001f);

        manager.noteOff (40);
        for (int b = 0; b < 240; ++b)
        {
            out.clear();
            manager.render (out, 0, 512);
            expect (allFinite (out));
        }

        expectEquals (manager.getActiveVoiceCount(), 0);

        beginTest ("MPE member-channel bend is per voice");
        VoiceManager mpe;
        mpe.prepare (48000.0, 512);
        mpe.noteOn (60, 1.0f, 2);
        mpe.setChannelBend (2, 0.5f);

        bool foundBend = false;
        for (int i = 0; i < kMaxVoices; ++i)
        {
            if (mpe.isVoiceActive (i))
            {
                const auto slot = mpe.getPitchBus().getSlot (i);
                expectWithinAbsoluteError (slot.bendNormalised, 0.5f, 0.001f);
                foundBend = true;
            }
        }
        expect (foundBend);

        mpe.noteOff (60, 3);
        expect (mpe.getActiveVoiceCount() > 0);
        mpe.noteOff (60, 2);
        mpe.allNotesOff();

        beginTest ("Sustain pedal holds notes until released");
        {
            VoiceManager sustained;
            sustained.prepare (48000.0, 512);
            VoiceSettings s;
            s.factoryTable = &table;
            s.subLevel = 0.0f;
            sustained.updateSettings (s);

            juce::AudioBuffer<float> buffer (2, 512);
            sustained.noteOn (45, 1.0f);
            sustained.setSustain (true);
            sustained.noteOff (45);

            for (int b = 0; b < 20; ++b)
            {
                buffer.clear();
                sustained.render (buffer, 0, 512);
            }
            expect (sustained.getActiveVoiceCount() > 0);

            sustained.setSustain (false);
            for (int b = 0; b < 240; ++b)
            {
                buffer.clear();
                sustained.render (buffer, 0, 512);
            }
            expectEquals (sustained.getActiveVoiceCount(), 0);
        }

        beginTest ("Mono mode retriggers without stuck voices");
        manager.setMode (VoiceManager::Mono);
        manager.noteOn (36, 1.0f);
        manager.noteOn (43, 1.0f);
        manager.noteOff (43);
        manager.noteOff (36);

        for (int b = 0; b < 240; ++b)
        {
            out.clear();
            manager.render (out, 0, 512);
        }

        expectEquals (manager.getActiveVoiceCount(), 0);
    }
};

class PluginSmokeTests final : public juce::UnitTest
{
public:
    PluginSmokeTests() : juce::UnitTest ("PluginSmoke", "PARACOSM") {}

    void runTest() override
    {
        beginTest ("Processor renders MIDI, captures, restores state and opens an editor");
        ACNAAudioProcessor proc;
        proc.prepareToPlay (48000.0, 512);
        proc.getApvts().getParameter (param::abyssFrame)->setValueNotifyingHost (0.55f);

        juce::AudioBuffer<float> buffer (2, 512);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 40, 0.9f), 0);

        buffer.clear();
        proc.processBlock (buffer, midi);
        expect (allFinite (buffer));

        float peak = 0.0f;
        for (int block = 0; block < 40; ++block)
        {
            buffer.clear();
            midi.clear();
            proc.processBlock (buffer, midi);
            expect (allFinite (buffer));
            peak = juce::jmax (peak, peakOf (buffer));
        }
        expect (peak > 0.0001f);
        expect (proc.getActiveVoiceCount() > 0);

        beginTest ("Pitch bend and SUBCORE remain stable");
        for (int block = 0; block < 10; ++block)
        {
            midi.clear();
            midi.addEvent (juce::MidiMessage::pitchWheel (1, block < 5 ? 12000 : 4000), 0);
            buffer.clear();
            proc.processBlock (buffer, midi);
            expect (allFinite (buffer));
        }

        beginTest ("Pitch-bend RPN range is accepted");
        midi.clear();
        midi.addEvent (juce::MidiMessage::controllerEvent (1, 101, 0), 0);
        midi.addEvent (juce::MidiMessage::controllerEvent (1, 100, 0), 0);
        midi.addEvent (juce::MidiMessage::controllerEvent (1, 6, 12), 0);
        midi.addEvent (juce::MidiMessage::pitchWheel (1, 12000), 10);
        buffer.clear();
        proc.processBlock (buffer, midi);
        expect (allFinite (buffer));

        beginTest ("Oversampling modes render safely");
        if (auto* os = proc.getApvts().getParameter (param::oversampling))
        {
            os->setValueNotifyingHost (0.5f); // 2x
            for (int block = 0; block < 8; ++block)
            {
                buffer.clear();
                midi.clear();
                proc.processBlock (buffer, midi);
                expect (allFinite (buffer));
            }

            os->setValueNotifyingHost (1.0f); // 4x
            for (int block = 0; block < 8; ++block)
            {
                buffer.clear();
                midi.clear();
                proc.processBlock (buffer, midi);
                expect (allFinite (buffer));
            }

            os->setValueNotifyingHost (0.0f); // off
            buffer.clear();
            midi.clear();
            proc.processBlock (buffer, midi);
            expect (allFinite (buffer));
        }

        beginTest ("Capture completes and reconstruction is safe");
        if (auto* p = proc.getApvts().getParameter (param::harvestSeconds))
            p->setValueNotifyingHost (p->convertTo0to1 (0.5f));
        if (auto* p = proc.getApvts().getParameter (param::rebirthSeconds))
            p->setValueNotifyingHost (p->convertTo0to1 (0.5f));

        proc.captureNow();
        for (int block = 0; block < 80; ++block)
        {
            buffer.clear();
            midi.clear();
            proc.processBlock (buffer, midi);
        }

        expect (proc.getCapturedLength() > 0);
        expect (! proc.isCapturing());
        expect (proc.hasCapturedMaterial());
        proc.reconstructNow();
        expect (proc.getStatusText().isNotEmpty());

        proc.rebirthNow();
        for (int block = 0; block < 80; ++block)
        {
            buffer.clear();
            midi.clear();
            proc.processBlock (buffer, midi);
        }
        expect (proc.hasRebirthMaterial());
        expect (proc.getRebirthGeneration() >= 1);

        beginTest ("State round-trip restores parameters");
        juce::MemoryBlock state;
        proc.getStateInformation (state);
        expect (state.getSize() > 0);

        proc.getApvts().getParameter (param::abyssFrame)->setValueNotifyingHost (0.1f);
        proc.setStateInformation (state.getData(), (int) state.getSize());
        expectWithinAbsoluteError (proc.getApvts().getParameter (param::abyssFrame)->getValue(), 0.55f, 0.01f);

        beginTest ("Patch files save and reload");
        {
            // State restore intentionally discards capture audio; recapture so
            // the sidecar path can be exercised.
            if (! proc.hasCapturedMaterial())
            {
                proc.captureNow();
                for (int block = 0; block < 80; ++block)
                {
                    buffer.clear();
                    midi.clear();
                    proc.processBlock (buffer, midi);
                }
            }
            if (! proc.hasRebirthMaterial())
            {
                proc.rebirthNow();
                for (int block = 0; block < 80; ++block)
                {
                    buffer.clear();
                    midi.clear();
                    proc.processBlock (buffer, midi);
                }
            }

            auto patchFile = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                 .getChildFile ("acna_paracosm_test.paracosm");
            patchFile.deleteFile();
            expect (proc.savePatchToFile (patchFile));
            expect (patchFile.existsAsFile());

            const auto harvestSidecar = patchFile.getSiblingFile (patchFile.getFileNameWithoutExtension() + "_harvest.wav");
            const auto rebirthSidecar = patchFile.getSiblingFile (patchFile.getFileNameWithoutExtension() + "_rebirth.wav");
            expect (harvestSidecar.existsAsFile());
            expect (rebirthSidecar.existsAsFile());

            proc.getApvts().getParameter (param::abyssFrame)->setValueNotifyingHost (0.1f);
            expect (proc.loadPatchFromFile (patchFile));
            expectWithinAbsoluteError (proc.getApvts().getParameter (param::abyssFrame)->getValue(), 0.55f, 0.01f);

            ACNAAudioProcessor restored;
            restored.prepareToPlay (48000.0, 512);
            expect (restored.loadPatchFromFile (patchFile));
            expect (restored.hasCapturedMaterial());
            expect (restored.hasRebirthMaterial());

            patchFile.deleteFile();
            harvestSidecar.deleteFile();
            rebirthSidecar.deleteFile();
        }

        beginTest ("Routing edits validate cycles");
        {
            juce::String error;
            expect (proc.addRoute ({ NodeId::Abyss, NodeId::Mutant, ConnectionKind::Audio, 0.5f, 0 }, error));
            expect (! proc.addRoute ({ NodeId::Mutant, NodeId::Abyss, ConnectionKind::Audio, 0.5f, 0 }, error));
            expect (error.isNotEmpty());
            proc.removeRoute ((int) NodeId::Abyss, (int) NodeId::Mutant, (int) ConnectionKind::Audio);
            proc.resetRoutes();
        }

        beginTest ("Editor can be created and destroyed");
        std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
        expect (editor != nullptr);
        if (editor != nullptr)
        {
            editor->setSize (1200, 800);
            expectEquals (editor->getWidth(), 1200);
            expectEquals (editor->getHeight(), 800);

            auto snapshot = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
            juce::File snapshotFile = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                          .getChildFile ("paracosm_editor_snapshot.png");
            snapshotFile.deleteFile();
            if (auto stream = std::unique_ptr<juce::FileOutputStream> (snapshotFile.createOutputStream()))
            {
                juce::PNGImageFormat png;
                png.writeImageToStream (snapshot, *stream);
                stream->flush();
            }

            if (auto* tabs = dynamic_cast<juce::TabbedComponent*> (editor->findChildWithID ("mainTabs")))
            {
                for (int i = 0; i < tabs->getNumTabs(); ++i)
                {
                    tabs->setCurrentTabIndex (i);
                    auto tabShot = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
                    juce::File tabFile = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                             .getChildFile ("paracosm_tab_" + juce::String (i) + ".png");
                    tabFile.deleteFile();
                    if (auto stream = std::unique_ptr<juce::FileOutputStream> (tabFile.createOutputStream()))
                    {
                        juce::PNGImageFormat png;
                        png.writeImageToStream (tabShot, *stream);
                        stream->flush();
                    }
                }

                tabs->setCurrentTabIndex (1);
                if (auto* engineTabs = dynamic_cast<juce::TabbedComponent*> (findComponentById (*editor, "engineTabs")))
                {
                    for (int i = 0; i < engineTabs->getNumTabs(); ++i)
                    {
                        engineTabs->setCurrentTabIndex (i);
                        auto engineShot = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
                        juce::File file = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                              .getChildFile ("paracosm_engine_" + juce::String (i) + ".png");
                        file.deleteFile();
                        if (auto stream = std::unique_ptr<juce::FileOutputStream> (file.createOutputStream()))
                        {
                            juce::PNGImageFormat png;
                            png.writeImageToStream (engineShot, *stream);
                            stream->flush();
                        }
                    }
                }
            }
        }
        editor.reset();

        proc.mutatePatch();
        expect (proc.getDnaCode().startsWith ("ACNA-"));

        midi.clear();
        midi.addEvent (juce::MidiMessage::allNotesOff (1), 0);
        buffer.clear();
        proc.processBlock (buffer, midi);
        proc.releaseResources();
    }
};

class UiLayoutTests final : public juce::UnitTest
{
public:
    UiLayoutTests() : juce::UnitTest ("UiLayout", "PARACOSM") {}

    void runTest() override
    {
        beginTest ("Cosmos view lays out all panels inside its bounds");
        ACNAAudioProcessor proc;
        CosmosView view (proc);
        view.setSize (1200, 700);

        for (int i = 0; i < view.getNumChildComponents(); ++i)
        {
            auto* child = view.getChildComponent (i);
            expect (child->getBounds().getWidth() > 0);
            expect (child->getBounds().getHeight() > 0);
            expect (view.getLocalBounds().contains (child->getBounds().getTopLeft()));
        }
    }
};

class StressTests final : public juce::UnitTest
{
public:
    StressTests() : juce::UnitTest ("Stress", "PARACOSM") {}

    void runTest() override
    {
        beginTest ("Random MIDI and parameter movement stays finite");
        ACNAAudioProcessor proc;
        proc.prepareToPlay (44100.0, 256);

        juce::Random rng (0x51ed27);
        juce::AudioBuffer<float> buffer (2, 256);
        juce::MidiBuffer midi;

        auto setParam = [&] (const char* id, float norm) {
            if (auto* p = proc.getApvts().getParameter (id))
                p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, norm));
        };

        float globalPeak = 0.0f;

        for (int block = 0; block < 800; ++block)
        {
            midi.clear();

            if (rng.nextFloat() < 0.25f)
            {
                const int note = 24 + rng.nextInt (48);
                midi.addEvent (juce::MidiMessage::noteOn (1, note, 0.4f + rng.nextFloat() * 0.6f),
                               rng.nextInt (numSamplesForStress));
            }
            if (rng.nextFloat() < 0.25f)
                midi.addEvent (juce::MidiMessage::noteOff (1, 24 + rng.nextInt (48)),
                               rng.nextInt (numSamplesForStress));
            if (rng.nextFloat() < 0.2f)
                midi.addEvent (juce::MidiMessage::pitchWheel (1, 2000 + rng.nextInt (12000)), 0);

            if (block % 20 == 0)
            {
                setParam (param::abyssFrame, rng.nextFloat());
                setParam (param::abyssFold, rng.nextFloat());
                setParam (param::fractureIndex, rng.nextFloat());
                setParam (param::fractureFeedback, rng.nextFloat());
                setParam (param::fractureRatio, rng.nextFloat());
                setParam (param::lfoRate, rng.nextFloat());
                setParam (param::shardMix, rng.nextFloat());
                setParam (param::shardPosition, rng.nextFloat());
                setParam (param::shardDensity, rng.nextFloat());
                setParam (param::phantomMix, rng.nextFloat());
                setParam (param::drive, rng.nextFloat());
                setParam (param::subWave, rng.nextFloat());
                setParam (param::subGlide, rng.nextFloat());
                setParam (param::routeAbyssToFracture, rng.nextFloat());
                setParam (param::routeFractureToAbyss, rng.nextFloat());
                setParam (param::phantomFreeze, rng.nextFloat() > 0.8f ? 1.0f : 0.0f);
                setParam (param::mutantLevel, rng.nextFloat());
                setParam (param::mutantDetune, rng.nextFloat());
                setParam (param::mutantStack, rng.nextFloat());
                setParam (param::mutantSync, rng.nextFloat());
                setParam (param::mutantRing, rng.nextFloat());
                setParam (param::parasiteLevel, rng.nextFloat());
                setParam (param::parasiteFeedback, rng.nextFloat());
                setParam (param::parasiteSelfMod, rng.nextFloat());
                setParam (param::voidLevel, rng.nextFloat());
                setParam (param::voidBits, rng.nextFloat());
                setParam (param::voidDownsample, rng.nextFloat());
                setParam (param::voidAlgorithm, rng.nextFloat());
            }

            buffer.clear();
            proc.processBlock (buffer, midi);
            expect (allFinite (buffer));

            const float peak = peakOf (buffer);
            globalPeak = juce::jmax (globalPeak, peak);
            expect (peak <= 1.001f);
        }

        expect (globalPeak > 0.001f);

        midi.clear();
        midi.addEvent (juce::MidiMessage::allNotesOff (1), 0);
        buffer.clear();
        proc.processBlock (buffer, midi);

        beginTest ("Prepared block-size guard fails safe");
        ACNAAudioProcessor guarded;
        guarded.prepareToPlay (48000.0, 256);
        juce::AudioBuffer<float> oversized (2, 512);
        oversized.clear();
        juce::MidiBuffer none;
        guarded.processBlock (oversized, none);
        expect (allFinite (oversized));
        expectWithinAbsoluteError (peakOf (oversized), 0.0f, 0.0001f);
    }

private:
    static constexpr int numSamplesForStress = 256;
};

class ExpansionEngineTests final : public juce::UnitTest
{
public:
    ExpansionEngineTests() : juce::UnitTest ("ExpansionEngines", "PARACOSM") {}

    void runTest() override
    {
        beginTest ("MUTANT renders a bounded oscillator stack");
        {
            MutantEngine mutant;
            mutant.prepare (48000.0, 512);
            VoiceSettings s;
            s.mutantLevel = 0.5f;
            s.mutantDetune = 18.0f;
            s.mutantStack = 4;
            s.mutantCutoff = 4000.0f;
            s.mutantRes = 1.1f;
            s.mutantSync = 0.4f;
            s.mutantRing = 0.2f;
            s.mutantDrive = 0.2f;
            mutant.setSettings (s);
            mutant.noteOn (40, 0.9f);

            juce::AudioBuffer<float> out (2, 512);
            float peak = 0.0f;
            for (int b = 0; b < 40; ++b)
            {
                out.clear();
                mutant.setSettings (s);
                mutant.render (out.getWritePointer (0), out.getWritePointer (1), 512);
                expect (allFinite (out));
                peak = juce::jmax (peak, peakOf (out));
            }
            expect (peak > 0.001f);
            expect (peak < 4.0f);
        }

        beginTest ("PARASITE stays stable at high feedback");
        {
            ParasiteEngine parasite;
            parasite.prepare (48000.0, 512);
            VoiceSettings s;
            s.parasiteLevel = 0.5f;
            s.parasiteFeedback = 0.94f;
            s.parasiteRatio = 2.3f;
            s.parasiteCutoff = 2500.0f;
            s.parasiteSelfMod = 0.35f;
            parasite.setSettings (s);
            parasite.noteOn (36, 1.0f);

            juce::AudioBuffer<float> out (2, 512);
            float peak = 0.0f;
            for (int b = 0; b < 120; ++b)
            {
                out.clear();
                parasite.setSettings (s);
                parasite.render (out.getWritePointer (0), out.getWritePointer (1), 512);
                expect (allFinite (out));
                peak = juce::jmax (peak, peakOf (out));
            }
            expect (peak > 0.001f);
            expect (peak < 4.0f);
        }

        beginTest ("VOID is bounded across algorithms");
        for (int algorithm = 0; algorithm < 3; ++algorithm)
        {
            VoidEngine voidEngine;
            voidEngine.prepare (48000.0, 512);
            VoiceSettings s;
            s.voidLevel = 0.5f;
            s.voidBits = 4.0f;
            s.voidDownsample = 8.0f;
            s.voidNoise = 0.7f;
            s.voidCutoff = 6000.0f;
            s.voidAlgorithm = algorithm;
            voidEngine.setSettings (s);
            voidEngine.noteOn (45, 1.0f);

            juce::AudioBuffer<float> out (2, 512);
            float peak = 0.0f;
            for (int b = 0; b < 30; ++b)
            {
                out.clear();
                voidEngine.setSettings (s);
                voidEngine.render (out.getWritePointer (0), out.getWritePointer (1), 512);
                expect (allFinite (out));
                peak = juce::jmax (peak, peakOf (out));
            }
            expect (peak > 0.0005f);
            expect (peak < 4.0f);
        }
    }
};

class DissectRebirthTests final : public juce::UnitTest
{
public:
    DissectRebirthTests() : juce::UnitTest ("DissectRebirth", "PARACOSM") {}

    void runTest() override
    {
        beginTest ("DISSECT slices capture with bounded output");
        Harvest harvest;
        harvest.prepare (48000.0, 2.0);
        harvest.beginCapture (0, 0.5);

        juce::AudioBuffer<float> filler (2, 512);
        for (int b = 0; b < 60; ++b)
        {
            for (int i = 0; i < 512; ++i)
            {
                const float s = 0.4f * std::sin (0.02f * (float) (b * 512 + i));
                filler.setSample (0, i, s);
                filler.setSample (1, i, -s);
            }
            harvest.pushBlock (filler, 0, 512);
        }

        expect (harvest.hasMaterial());

        Dissect dissect;
        dissect.prepare (48000.0);
        DissectSettings settings;
        settings.mix = 0.8f;
        settings.sliceMs = 90.0f;
        settings.stretch = 1.4f;
        settings.order = 2;

        juce::AudioBuffer<float> out (2, 512);
        float peak = 0.0f;
        for (int b = 0; b < 120; ++b)
        {
            out.clear();
            dissect.process (out, 0, 512, harvest, settings);
            expect (allFinite (out));
            peak = juce::jmax (peak, peakOf (out));
        }
        expect (peak > 0.0005f);
        expect (peak < 4.0f);

        beginTest ("REBIRTH captures and loops a generation");
        Rebirth rebirth;
        rebirth.prepare (48000.0);
        expect (! rebirth.hasMaterial());

        rebirth.beginCapture (0.5);
        expect (rebirth.isCapturing());

        for (int b = 0; b < 60; ++b)
        {
            for (int i = 0; i < 512; ++i)
            {
                const float s = 0.35f * std::sin (0.03f * (float) (b * 512 + i));
                filler.setSample (0, i, s);
                filler.setSample (1, i, -s);
            }
            rebirth.pushBlock (filler, 0, 512);
        }

        expect (! rebirth.isCapturing());
        expect (rebirth.hasMaterial());
        expectEquals (rebirth.getGeneration(), 1);

        peak = 0.0f;
        for (int b = 0; b < 120; ++b)
        {
            out.clear();
            rebirth.process (out, 0, 512, 0.8f, 7.0f, true);
            expect (allFinite (out));
            peak = juce::jmax (peak, peakOf (out));
        }
        expect (peak > 0.0005f);
        expect (peak < 1.2f);

        beginTest ("Rebirth recalls completed generations");
        rebirth.nextGeneration();
        const int slotAfterNext = rebirth.getActiveSlot();
        expect (slotAfterNext >= 0 && slotAfterNext < 4);
        expect (rebirth.hasMaterial());
    }
};

class PresetTests final : public juce::UnitTest
{
public:
    PresetTests() : juce::UnitTest ("Presets", "PARACOSM") {}

    void runTest() override
    {
        beginTest ("Factory presets apply parameter overrides");
        TestHostProcessor host;
        PresetManager presets (host.apvts);

        expect (presets.getNumPresets() >= 5);
        expect (presets.getPresetName (0).isNotEmpty());

        presets.applyPreset (1);
        expectEquals (presets.getCurrentIndex(), 1);
        expect (presets.getPresetName (1) == "ABYSS REESE");

        if (auto* p = host.apvts.getRawParameterValue (param::abyssFrame))
            expectWithinAbsoluteError (p->load(), 0.12f, 0.01f);
        if (auto* p = host.apvts.getRawParameterValue (param::mutantLevel))
            expectWithinAbsoluteError (p->load(), 0.45f, 0.01f);

        beginTest ("Init preset restores defaults");
        presets.applyPreset (0);
        if (auto* p = host.apvts.getRawParameterValue (param::abyssFrame))
            expectWithinAbsoluteError (p->load(), 0.3f, 0.01f);
        if (auto* p = host.apvts.getRawParameterValue (param::mutantLevel))
            expectWithinAbsoluteError (p->load(), 0.0f, 0.01f);

        beginTest ("Crossbreed blends timbre but preserves structure");
        presets.applyPreset (0);
        if (auto* p = host.apvts.getParameter (param::voiceMode))
            p->setValueNotifyingHost (2.0f / 2.0f);
        presets.crossbreed (1, 1.0f);
        if (auto* p = host.apvts.getRawParameterValue (param::abyssFrame))
            expectWithinAbsoluteError (p->load(), 0.12f, 0.01f);
        if (auto* p = host.apvts.getRawParameterValue (param::voiceMode))
            expectWithinAbsoluteError (p->load(), 2.0f, 0.01f);
        expectEquals (presets.getCurrentIndex(), -1);

        beginTest ("Custom state marks the preset selection as custom");
        presets.markCustom();
        expectEquals (presets.getCurrentIndex(), -1);
    }
};

class RoutingTests final : public juce::UnitTest
{
public:
    RoutingTests() : juce::UnitTest ("Routing", "PARACOSM") {}

    void runTest() override
    {
        beginTest ("Publisher copies the validated graph");
        AudioGraph graph;
        RoutingPublisher publisher;
        publisher.publish (graph);

        RoutingTable table;
        expect (publisher.read (table));
        expectEquals (table.count, (int) graph.getConnections().size());
        expect (table.count >= 6);

        beginTest ("Voice output follows the routing table");
        static Wavetable factory = Wavetable::createFactory (16);

        VoiceManager manager;
        manager.prepare (48000.0, 512);

        VoiceSettings settings;
        settings.factoryTable = &factory;
        settings.abyssLevel = 0.7f;
        settings.fractureLevel = 0.0f;
        settings.subLevel = 0.0f;
        manager.updateSettings (settings);

        RoutingTable abyssOnly;
        abyssOnly.count = 1;
        abyssOnly.edges[0] = { (int) NodeId::Abyss, (int) NodeId::Output,
                               (int) ConnectionKind::Audio, 1.0f, 0 };

        manager.setRouting (abyssOnly);
        juce::AudioBuffer<float> out (2, 512);
        manager.noteOn (40, 1.0f);
        float peak = 0.0f;
        for (int b = 0; b < 20; ++b)
        {
            out.clear();
            manager.render (out, 0, 512);
            expect (allFinite (out));
            peak = juce::jmax (peak, peakOf (out));
        }
        expect (peak > 0.0001f);

        manager.allNotesOff();
        RoutingTable empty;
        manager.setRouting (empty);
        manager.noteOn (40, 1.0f);
        peak = 0.0f;
        for (int b = 0; b < 20; ++b)
        {
            out.clear();
            manager.render (out, 0, 512);
            peak = juce::jmax (peak, peakOf (out));
        }
        expectWithinAbsoluteError (peak, 0.0f, 0.00001f);
    }
};

// juce::UnitTest registrations live in static instances.
static EventBusTests eventBusTests;
static PitchBusTests pitchBusTests;
static WavetableTests wavetableTests;
static AudioGraphTests audioGraphTests;
static EnvelopeTests envelopeTests;
static SubVoiceTests subVoiceTests;
static HarvestTests harvestTests;
static ReconstructTests reconstructTests;
static ShardTests shardTests;
static PhantomTests phantomTests;
static ModulationTests modulationTests;
static StateTests stateTests;
static VoiceManagerTests voiceManagerTests;
static PluginSmokeTests pluginSmokeTests;
static UiLayoutTests uiLayoutTests;
static StressTests stressTests;
static ExpansionEngineTests expansionEngineTests;
static DissectRebirthTests dissectRebirthTests;
static PresetTests presetTests;
static RoutingTests routingTests;

int runParacosmTests()
{
    juce::UnitTestRunner runner;
    runner.setAssertOnFailure (false);
    runner.runAllTests();

    int failures = 0;
    for (int i = 0; i < runner.getNumResults(); ++i)
    {
        if (auto* result = runner.getResult (i))
        {
            failures += result->failures;
            if (result->failures > 0)
            {
                std::cout << "FAIL " << result->unitTestName << " / "
                          << result->subcategoryName << " (" << result->failures << ")\n";
                for (const auto& message : result->messages)
                    std::cout << "   " << message << "\n";
            }
        }
    }

    std::cout << "\nPARACOSM tests: " << (failures == 0 ? "PASS" : "FAIL")
              << " (" << failures << " failures)" << std::endl;
    return failures;
}
} // namespace acna

int main()
{
    juce::ScopedJuceInitialiser_GUI initialiser;
    return acna::runParacosmTests() == 0 ? 0 : 1;
}
