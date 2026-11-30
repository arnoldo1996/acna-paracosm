#include "PluginProcessor.h"
#include "Plugin/ParameterIDs.h"
#include "Plugin/PluginEditor.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <juce_audio_formats/juce_audio_formats.h>

namespace acna
{
namespace
{
constexpr int kStateVersion = 1;

juce::File materialSidecar (const juce::File& patchFile, const juce::String& suffix)
{
    return patchFile.getSiblingFile (patchFile.getFileNameWithoutExtension() + suffix + ".wav");
}

bool writeStereoWav (const juce::File& file, const std::vector<float>& left,
                     const std::vector<float>& right, double sampleRate)
{
    const int length = (int) juce::jmin (left.size(), right.size());
    if (length <= 0)
        return false;

    juce::AudioBuffer<float> buffer (2, length);
    buffer.copyFrom (0, 0, left.data(), length);
    buffer.copyFrom (1, 0, right.data(), length);

    juce::WavAudioFormat format;
    auto fileStream = file.createOutputStream();
    if (fileStream == nullptr)
        return false;

    std::unique_ptr<juce::OutputStream> stream = std::move (fileStream);

    auto options = juce::AudioFormatWriterOptions {}
                       .withSampleRate (sampleRate)
                       .withNumChannels (2)
                       .withBitsPerSample (24);

    auto writer = format.createWriterFor (stream, options);
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer (buffer, 0, length);
}

bool readStereoWav (const juce::File& file, std::vector<float>& left,
                    std::vector<float>& right, double& sampleRate)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples <= 0)
        return false;

    const int length = (int) juce::jmin (reader->lengthInSamples, (juce::int64) 1920000);
    juce::AudioBuffer<float> buffer ((int) reader->numChannels, length);
    reader->read (&buffer, 0, length, 0, true, true);

    left.assign ((size_t) length, 0.0f);
    right.assign ((size_t) length, 0.0f);
    std::copy (buffer.getReadPointer (0), buffer.getReadPointer (0) + length, left.begin());

    if (buffer.getNumChannels() > 1)
        std::copy (buffer.getReadPointer (1), buffer.getReadPointer (1) + length, right.begin());
    else
        right = left;

    sampleRate = reader->sampleRate;
    return true;
}

float clamp01 (float v) { return juce::jlimit (0.0f, 1.0f, v); }

std::atomic<float>* rawParam (juce::AudioProcessorValueTreeState& apvts, const char* id)
{
    return apvts.getRawParameterValue (id);
}

float valueOf (juce::AudioProcessorValueTreeState& apvts, const char* id)
{
    if (auto* p = rawParam (apvts, id))
        return p->load();
    return 0.0f;
}

int choiceOf (juce::AudioProcessorValueTreeState& apvts, const char* id)
{
    return (int) valueOf (apvts, id);
}
} // namespace

ACNAAudioProcessor::ACNAAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undoManager, juce::String (StateManager::kStateType), createParameterLayout()),
      presets (apvts)
{
    factoryTable = Wavetable::createFactory (kFactoryTableFrames);

    for (auto& slot : scope)
        slot.store (0.0f, std::memory_order_relaxed);

    voiceManager.setMode (choiceOf (apvts, param::voiceMode));
    updateDna();

    std::string graphError;
    graphStatus = routingGraph.validate (&graphError) ? "VALIDATED" : juce::String (graphError);
    routingPublisher.publish (routingGraph);
    materialStatus = "NO MATERIAL";
    statusText = "READY";
}

void ACNAAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 48000.0;
    preparedBlockSize = juce::jmax (1, samplesPerBlock);

    voiceManager.prepare (currentSampleRate, preparedBlockSize);
    lfo.prepare (currentSampleRate);
    mseg.prepare (currentSampleRate);
    randomMod.prepare (currentSampleRate);

    harvest.prepare (currentSampleRate, kMaxCaptureSeconds);
    dissect.prepare (currentSampleRate);
    shard.prepare (currentSampleRate);
    phantom.prepare (currentSampleRate);
    rebirth.prepare (currentSampleRate);

    juce::dsp::ProcessSpec spec { currentSampleRate, (juce::uint32) preparedBlockSize, 2 };
    compressor.prepare (spec);    compressor.setAttack (10.0f);
    compressor.setRelease (120.0f);
    compressor.setThreshold (-18.0f);
    compressor.setRatio (3.0f);

    oversampler2x = std::make_unique<juce::dsp::Oversampling<float>> (
        2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
    oversampler4x = std::make_unique<juce::dsp::Oversampling<float>> (
        2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
    oversampler2x->initProcessing ((size_t) preparedBlockSize);
    oversampler4x->initProcessing ((size_t) preparedBlockSize);
    oversampler2x->reset();
    oversampler4x->reset();

    reportedOversampling = choiceOf (apvts, param::oversampling);
    const int initialLatency = reportedOversampling == 1 ? (int) oversampler2x->getLatencyInSamples()
                             : reportedOversampling == 2 ? (int) oversampler4x->getLatencyInSamples()
                                                         : 0;
    setLatencySamples (initialLatency);

    eventBus.clear();
    setLatencySamples (0);

    for (auto& slot : scope)
        slot.store (0.0f, std::memory_order_relaxed);

    meterLevel[0].store (0.0f, std::memory_order_relaxed);
    meterLevel[1].store (0.0f, std::memory_order_relaxed);
    scopeWriteIndex.store (0, std::memory_order_relaxed);
    scopeCounter = 0;
    rpnMsb = rpnLsb = 127;
    cpuLoad.store (0.0f, std::memory_order_relaxed);

    prepared = true;
    buildSettings (preparedBlockSize);

    if (routingPublisher.read (activeRouting))
        voiceManager.setRouting (activeRouting);
}

void ACNAAudioProcessor::releaseResources()
{
    prepared = false;
    voiceManager.allNotesOff();
}

bool ACNAAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (! layouts.getMainInputChannelSet().isDisabled())
        return false;

    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void ACNAAudioProcessor::pushMidiEvents (const juce::MidiBuffer& midi, int numSamples)
{
    eventBus.clear();

    for (const auto metadata : midi)
    {
        const auto message = metadata.getMessage();
        TimedEvent event;
        event.sampleOffset = juce::jlimit (0, juce::jmax (0, numSamples - 1), metadata.samplePosition);

        if (message.isNoteOn())
        {
            event.type = TimedEvent::Type::NoteOn;
            event.note = message.getNoteNumber();
            event.channel = message.getChannel();
            event.value = message.getFloatVelocity();
        }
        else if (message.isNoteOff() || (message.isNoteOn() && message.getVelocity() == 0))
        {
            event.type = TimedEvent::Type::NoteOff;
            event.note = message.getNoteNumber();
            event.channel = message.getChannel();
        }
        else if (message.isChannelPressure())
        {
            event.type = TimedEvent::Type::ChannelPressure;
            event.channel = message.getChannel();
            event.value = (float) message.getChannelPressureValue() / 127.0f;
        }
        else if (message.isPitchWheel())
        {
            event.type = TimedEvent::Type::PitchBend;
            event.channel = message.getChannel();
            event.value = ((float) message.getPitchWheelValue() - 8192.0f) / 8192.0f;
        }
        else if (message.isController())
        {
            const int cc = message.getControllerNumber();
            const int value = message.getControllerValue();

            if (cc == 64)
            {
                event.type = TimedEvent::Type::Sustain;
                event.value = value >= 64 ? 1.0f : 0.0f;
            }
            else if (cc == 74)
            {
                event.type = TimedEvent::Type::Timbre;
                event.channel = message.getChannel();
                event.value = (float) value / 127.0f;
            }
            else if (cc == 101)
            {
                rpnMsb = value;
                continue;
            }
            else if (cc == 100)
            {
                rpnLsb = value;
                continue;
            }
            else if (cc == 6 && rpnMsb == 0 && rpnLsb == 0)
            {
                event.type = TimedEvent::Type::PitchBendRange;
                event.value = (float) juce::jlimit (1, 24, value);
                rpnMsb = rpnLsb = 127;
            }
            else
            {
                continue;
            }
        }
        else if (message.isAllNotesOff() || message.isAllSoundOff())
        {
            event.type = TimedEvent::Type::AllNotesOff;
        }
        else
        {
            continue;
        }

        eventBus.push (event);
    }
}

void ACNAAudioProcessor::handleEvent (const TimedEvent& event)
{
    switch (event.type)
    {
        case TimedEvent::Type::NoteOn:
            voiceManager.noteOn (event.note, event.value, event.channel);
            break;

        case TimedEvent::Type::NoteOff:
            voiceManager.noteOff (event.note, event.channel);
            break;

        case TimedEvent::Type::PitchBend:
            voiceManager.setChannelBend (event.channel, event.value);
            break;

        case TimedEvent::Type::PitchBendRange:
            voiceManager.setUpperBendRange (event.value);
            break;

        case TimedEvent::Type::ChannelPressure:
            voiceManager.setChannelPressure (event.channel, event.value);
            break;

        case TimedEvent::Type::Timbre:
            voiceManager.setChannelTimbre (event.channel, event.value);
            break;

        case TimedEvent::Type::Sustain:
            voiceManager.setSustain (event.value > 0.5f);
            break;

        case TimedEvent::Type::AllNotesOff:
            voiceManager.allNotesOff();
            break;
    }
}

void ACNAAudioProcessor::buildSettings (int numSamples)
{
    settings = VoiceSettings {};

    settings.abyssFrame = valueOf (apvts, param::abyssFrame);
    settings.abyssFold = valueOf (apvts, param::abyssFold);
    settings.abyssDetune = valueOf (apvts, param::abyssDetune);
    settings.abyssCutoff = valueOf (apvts, param::abyssCutoff);
    settings.abyssRes = valueOf (apvts, param::abyssRes);
    settings.abyssPitch = valueOf (apvts, param::abyssPitch);
    settings.abyssLevel = valueOf (apvts, param::abyssLevel);
    settings.useCapturedTable = choiceOf (apvts, param::abyssSource) == 1 && customTableValid.load (std::memory_order_acquire);

    settings.fractureRatio = valueOf (apvts, param::fractureRatio);
    settings.fractureIndex = valueOf (apvts, param::fractureIndex);
    settings.fractureFeedback = valueOf (apvts, param::fractureFeedback);
    settings.fractureFold = valueOf (apvts, param::fractureFold);
    settings.fractureCutoff = valueOf (apvts, param::fractureCutoff);
    settings.fractureRes = valueOf (apvts, param::fractureRes);
    settings.fracturePitch = valueOf (apvts, param::fracturePitch);
    settings.fractureLevel = valueOf (apvts, param::fractureLevel);

    settings.mutantLevel = valueOf (apvts, param::mutantLevel);
    settings.mutantDetune = valueOf (apvts, param::mutantDetune);
    settings.mutantStack = juce::roundToInt (valueOf (apvts, param::mutantStack));
    settings.mutantSync = valueOf (apvts, param::mutantSync);
    settings.mutantRing = valueOf (apvts, param::mutantRing);
    settings.mutantWave = choiceOf (apvts, param::mutantWave);
    settings.mutantCutoff = valueOf (apvts, param::mutantCutoff);
    settings.mutantRes = valueOf (apvts, param::mutantRes);
    settings.mutantPitch = valueOf (apvts, param::mutantPitch);
    settings.mutantDrive = valueOf (apvts, param::mutantDrive);

    settings.parasiteLevel = valueOf (apvts, param::parasiteLevel);
    settings.parasiteFeedback = valueOf (apvts, param::parasiteFeedback);
    settings.parasiteRatio = valueOf (apvts, param::parasiteRatio);
    settings.parasiteCutoff = valueOf (apvts, param::parasiteCutoff);
    settings.parasiteSelfMod = valueOf (apvts, param::parasiteSelfMod);
    settings.parasitePitch = valueOf (apvts, param::parasitePitch);

    settings.voidLevel = valueOf (apvts, param::voidLevel);
    settings.voidBits = valueOf (apvts, param::voidBits);
    settings.voidDownsample = valueOf (apvts, param::voidDownsample);
    settings.voidNoise = valueOf (apvts, param::voidNoise);
    settings.voidCutoff = valueOf (apvts, param::voidCutoff);
    settings.voidPitch = valueOf (apvts, param::voidPitch);
    settings.voidAlgorithm = choiceOf (apvts, param::voidAlgorithm);

    settings.ampAttack = valueOf (apvts, param::ampAttack);
    settings.ampDecay = valueOf (apvts, param::ampDecay);
    settings.ampSustain = valueOf (apvts, param::ampSustain);
    settings.ampRelease = valueOf (apvts, param::ampRelease);
    settings.glideTime = valueOf (apvts, param::glideTime);

    settings.subWave = choiceOf (apvts, param::subWave);
    settings.subOctave = juce::roundToInt (valueOf (apvts, param::subOctave));
    settings.subLevel = valueOf (apvts, param::subLevel);
    settings.subPitchOffset = valueOf (apvts, param::subPitchOffset);
    settings.subGlide = valueOf (apvts, param::subGlide);
    settings.subDrive = valueOf (apvts, param::subDrive);
    settings.subBendRange = valueOf (apvts, param::subBendRange);
    settings.subFollowPitch = valueOf (apvts, param::subFollowPitch) > 0.5f;
    settings.subFollowGate = valueOf (apvts, param::subFollowGate) > 0.5f;
    settings.subFollowBend = valueOf (apvts, param::subFollowBend) > 0.5f;
    settings.subPhaseReset = valueOf (apvts, param::subPhaseReset) > 0.5f;
    settings.subMono = valueOf (apvts, param::subMono) > 0.5f;
    settings.subAttack = valueOf (apvts, param::subAttack);
    settings.subDecay = valueOf (apvts, param::subDecay);
    settings.subSustain = valueOf (apvts, param::subSustain);
    settings.subRelease = valueOf (apvts, param::subRelease);

    settings.abyssToFracture = valueOf (apvts, param::routeAbyssToFracture);
    settings.fractureToAbyssFm = valueOf (apvts, param::routeFractureToAbyss);
    settings.routeFeedback = valueOf (apvts, param::routeFeedback);

    if (customTableValid.load (std::memory_order_acquire))
        settings.capturedTable = &customTables[(size_t) activeCustomTable.load (std::memory_order_acquire)];
    else
        settings.capturedTable = nullptr;

    settings.factoryTable = &factoryTable;

    // ---- MUTATION ---------------------------------------------------------
    float modTable = 0.0f, modFilter = 0.0f, modFm = 0.0f, modFold = 0.0f, modSub = 0.0f, modDrive = 0.0f;
    float modMutantLevel = 0.0f, modMutantCutoff = 0.0f, modParasiteFeedback = 0.0f, modVoidCutoff = 0.0f;

    auto route = [&] (int destination, float amount) {
        switch (destination)
        {
            case 1: modTable += amount; break;
            case 2: modFilter += amount; break;
            case 3: modFm += amount; break;
            case 4: modFold += amount; break;
            case 5: modSub += amount; break;
            case 6: modDrive += amount; break;
            case 7: modMutantLevel += amount; break;
            case 8: modMutantCutoff += amount; break;
            case 9: modParasiteFeedback += amount; break;
            case 10: modVoidCutoff += amount; break;
            default: break;
        }
    };

    lfo.setShape (choiceOf (apvts, param::lfoShape));
    lfo.setRate (valueOf (apvts, param::lfoRate));
    lfo.setDepth (valueOf (apvts, param::lfoDepth));
    route (choiceOf (apvts, param::lfoDest), lfo.render (numSamples));

    mseg.setRate (valueOf (apvts, param::msegRate));
    mseg.setDepth (valueOf (apvts, param::msegDepth));
    route (choiceOf (apvts, param::msegDest), mseg.render (numSamples));

    randomMod.setRate (valueOf (apvts, param::randomRate));
    randomMod.setDepth (valueOf (apvts, param::randomDepth));
    randomMod.setSmoothing (valueOf (apvts, param::randomSmooth));
    route (choiceOf (apvts, param::randomDest), randomMod.render (numSamples));

    settings.abyssFrame = clamp01 (settings.abyssFrame + modTable * 0.5f);
    settings.abyssCutoff = juce::jlimit (30.0f, 20000.0f, settings.abyssCutoff * std::pow (2.0f, modFilter * 4.0f));
    settings.fractureCutoff = juce::jlimit (100.0f, 18000.0f, settings.fractureCutoff * std::pow (2.0f, modFilter * 4.0f));
    settings.fractureIndex = juce::jlimit (0.0f, 10.0f, settings.fractureIndex + modFm * 5.0f);
    settings.abyssFold = clamp01 (settings.abyssFold + modFold * 0.45f);
    settings.fractureFold = clamp01 (settings.fractureFold + modFold * 0.45f);
    settings.subPitchOffset = juce::jlimit (-24.0f, 24.0f, settings.subPitchOffset + modSub * 12.0f);
    settings.mutantLevel = clamp01 (settings.mutantLevel + modMutantLevel * 0.5f);
    settings.mutantCutoff = juce::jlimit (40.0f, 18000.0f, settings.mutantCutoff * std::pow (2.0f, modMutantCutoff * 3.0f));
    settings.parasiteFeedback = juce::jlimit (0.0f, 0.95f, settings.parasiteFeedback + modParasiteFeedback * 0.3f);
    settings.voidCutoff = juce::jlimit (100.0f, 18000.0f, settings.voidCutoff * std::pow (2.0f, modVoidCutoff * 3.0f));

    // Store the drive modulation as a tiny offset in an otherwise unused
    // routing field would be opaque; instead the processor applies it in
    // processEffects through this member-local cache.
    pendingDriveMod = modDrive;

    voiceManager.updateSettings (settings);
}

void ACNAAudioProcessor::consumeCaptureRequest()
{
    if (! captureRequested.exchange (false, std::memory_order_acq_rel))
        return;

    harvest.beginCapture (pendingCaptureSource.load (std::memory_order_relaxed),
                          pendingCaptureSeconds.load (std::memory_order_relaxed));
    statusText = "CAPTURING";
}

void ACNAAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    jassert (buffer.getNumSamples() <= preparedBlockSize);

    const auto blockStartTicks = juce::Time::getHighResolutionTicks();
    const int numSamples = buffer.getNumSamples();
    buffer.clear();

    if (numSamples <= 0)
        return;

    if (! prepared)
    {
        jassertfalse;
        return;
    }

    // prepareToPlay() is given the host's declared maximum. If a host violates
    // that contract, fail safe rather than writing past the preallocated voice
    // buffers. This is intentionally a hard guard, not an allocation path.
    if (numSamples > preparedBlockSize)
    {
        jassertfalse;
        return;
    }

    consumeCaptureRequest();

    if (rebirthRequested.exchange (false, std::memory_order_acq_rel))
        rebirth.beginCapture (pendingRebirthSeconds.load (std::memory_order_relaxed));

    if (routingPublisher.read (activeRouting))
        voiceManager.setRouting (activeRouting);

    buildSettings (numSamples);

    voiceManager.setMode (choiceOf (apvts, param::voiceMode));

    pushMidiEvents (midiMessages, numSamples);

    TimedEvent events[kMaxEventsPerBlock];
    int numEvents = 0;
    TimedEvent event;
    while (numEvents < kMaxEventsPerBlock && eventBus.pop (event))
        events[numEvents++] = event;

    // Host MIDI is normally sorted; make that guarantee explicit.
    for (int i = 1; i < numEvents; ++i)
    {
        int j = i;
        while (j > 0 && events[j - 1].sampleOffset > events[j].sampleOffset)
        {
            std::swap (events[j - 1], events[j]);
            --j;
        }
    }

    int position = 0;
    for (int i = 0; i < numEvents; ++i)
    {
        const int offset = juce::jlimit (position, numSamples, events[i].sampleOffset);
        if (offset > position)
        {
            voiceManager.render (buffer, position, offset - position);
            position = offset;
        }
        handleEvent (events[i]);
    }

    if (position < numSamples)
        voiceManager.render (buffer, position, numSamples - position);

    activeVoiceDisplay.store (voiceManager.getActiveVoiceCount(), std::memory_order_relaxed);

    // HARVEST: engine tap (after voices, before REGENESIS / FX).
    if (harvest.getSource() == (int) CaptureSource::Engine)
        harvest.pushBlock (buffer, 0, numSamples);

    // DISSECT temporal slicing of HARVEST material.
    DissectSettings dissectSettings;
    dissectSettings.mix = valueOf (apvts, param::dissectMix);
    dissectSettings.sliceMs = valueOf (apvts, param::dissectSliceMs);
    dissectSettings.stretch = valueOf (apvts, param::dissectStretch);
    dissectSettings.order = choiceOf (apvts, param::dissectOrder);
    dissect.process (buffer, 0, numSamples, harvest, dissectSettings);

    // SHARD granular playback from HARVEST material.
    ShardSettings shardSettings;
    shardSettings.mix = valueOf (apvts, param::shardMix);
    shardSettings.position = valueOf (apvts, param::shardPosition);
    shardSettings.sizeMs = valueOf (apvts, param::shardSize);
    shardSettings.density = valueOf (apvts, param::shardDensity);
    shardSettings.scatter = valueOf (apvts, param::shardScatter);
    shardSettings.pitchSemitones = valueOf (apvts, param::shardPitch);
    shardSettings.reverse = valueOf (apvts, param::shardReverse) > 0.5f;
    shard.process (buffer, 0, numSamples, harvest, shardSettings);

    // PHANTOM spectral freeze send.
    phantom.process (buffer, 0, numSamples,
                     valueOf (apvts, param::phantomFreeze) > 0.5f,
                     valueOf (apvts, param::phantomMix));

    // REBIRTH generation layer (looped resampled output).
    rebirth.process (buffer, 0, numSamples,
                     valueOf (apvts, param::rebirthMix),
                     valueOf (apvts, param::rebirthPitch),
                     valueOf (apvts, param::rebirthReverse) > 0.5f);

    // HARVEST: bus tap.
    if (harvest.getSource() == (int) CaptureSource::Bus)
        harvest.pushBlock (buffer, 0, numSamples);

    const int oversamplingMode = choiceOf (apvts, param::oversampling);
    if (oversamplingMode != reportedOversampling)
    {
        reportedOversampling = oversamplingMode;

        const int latency = oversamplingMode == 1 && oversampler2x != nullptr
                                ? (int) oversampler2x->getLatencyInSamples()
                            : oversamplingMode == 2 && oversampler4x != nullptr
                                ? (int) oversampler4x->getLatencyInSamples()
                                : 0;
        setLatencySamples (latency);
        if (oversampler2x != nullptr) oversampler2x->reset();
        if (oversampler4x != nullptr) oversampler4x->reset();
    }

    if (oversamplingMode > 0)
    {
        auto* oversampler = oversamplingMode == 2 ? oversampler4x.get() : oversampler2x.get();
        if (oversampler != nullptr)
        {
            juce::dsp::AudioBlock<float> block (buffer);
            auto upsampled = oversampler->processSamplesUp (block);

            const float driveAmount = clamp01 (valueOf (apvts, param::drive) + pendingDriveMod * 0.5f);
            if (driveAmount > 0.001f)
            {
                const float amount = 1.0f + driveAmount * 7.0f;
                const float norm = std::tanh (amount);

                for (size_t ch = 0; ch < upsampled.getNumChannels(); ++ch)
                {
                    auto* data = upsampled.getChannelPointer (ch);
                    for (size_t i = 0; i < upsampled.getNumSamples(); ++i)
                        data[i] = std::tanh (data[i] * amount) / norm;
                }
            }

            oversampler->processSamplesDown (block);
            processEffects (buffer, numSamples, pendingDriveMod, false);
        }
        else
        {
            processEffects (buffer, numSamples, pendingDriveMod, true);
        }
    }
    else
    {
        processEffects (buffer, numSamples, pendingDriveMod, true);
    }

    // REBIRTH captures the processed master output.
    rebirth.pushBlock (buffer, 0, numSamples);

    // HARVEST: master tap.
    if (harvest.getSource() == (int) CaptureSource::Master)
        harvest.pushBlock (buffer, 0, numSamples);

    publishScope (buffer, numSamples);
    updateMeters (buffer, numSamples);

    const double elapsed = juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - blockStartTicks);
    const double available = (double) numSamples / currentSampleRate;
    if (available > 0.0)
        cpuLoad.store (0.92f * cpuLoad.load (std::memory_order_relaxed)
                           + 0.08f * (float) juce::jlimit (0.0, 1.0, elapsed / available),
                       std::memory_order_relaxed);
}

void ACNAAudioProcessor::processEffects (juce::AudioBuffer<float>& buffer, int numSamples,
                                         float extraDrive, bool applyDrive)
{
    auto* left = buffer.getWritePointer (0);
    auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : left;

    const float driveAmount = clamp01 (valueOf (apvts, param::drive) + extraDrive * 0.5f);
    if (applyDrive && driveAmount > 0.001f)
    {
        const float amount = 1.0f + driveAmount * 7.0f;
        const float norm = std::tanh (amount);
        for (int i = 0; i < numSamples; ++i)
        {
            left[i] = std::tanh (left[i] * amount) / norm;
            if (right != left)
                right[i] = std::tanh (right[i] * amount) / norm;
        }
    }

    const float ratio = juce::jmax (1.0f, valueOf (apvts, param::compRatio));
    if (ratio > 1.05f)
    {
        compressor.setThreshold (valueOf (apvts, param::compThreshold));
        compressor.setRatio (ratio);
        juce::dsp::AudioBlock<float> block (buffer);
        juce::dsp::ProcessContextReplacing<float> context (block);
        compressor.process (context);
    }

    const float width = valueOf (apvts, param::stereoWidth);
    if (buffer.getNumChannels() > 1 && std::abs (width - 1.0f) > 0.001f)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const float mid = 0.5f * (left[i] + right[i]);
            const float side = 0.5f * (left[i] - right[i]) * width;
            left[i] = mid + side;
            right[i] = mid - side;
        }
    }

    const float gain = juce::Decibels::decibelsToGain (valueOf (apvts, param::outputGain));
    const bool limiter = valueOf (apvts, param::limiterOn) > 0.5f;

    for (int i = 0; i < numSamples; ++i)
    {
        float l = left[i] * gain;
        float r = right != left ? right[i] * gain : l;

        if (limiter)
        {
            l = std::tanh (l * 1.15f);
            r = std::tanh (r * 1.15f);
        }

        left[i] = juce::jlimit (-1.0f, 1.0f, l);
        if (right != left)
            right[i] = juce::jlimit (-1.0f, 1.0f, r);
    }
}

void ACNAAudioProcessor::publishScope (const juce::AudioBuffer<float>& buffer, int numSamples)
{
    const int channels = juce::jmin (2, buffer.getNumChannels());
    if (channels <= 0)
        return;

    const auto* left = buffer.getReadPointer (0);
    const auto* right = channels > 1 ? buffer.getReadPointer (1) : left;

    // Decimate so the display covers a useful time window.
    constexpr int stride = 16;
    int write = scopeWriteIndex.load (std::memory_order_relaxed);

    for (int i = 0; i < numSamples; i += stride)
    {
        scope[(size_t) write].store (0.5f * (left[i] + right[i]), std::memory_order_relaxed);
        write = (write + 1) % kScopeSize;
    }

    ++scopeCounter;
    scopeWriteIndex.store (write, std::memory_order_release);
}

void ACNAAudioProcessor::updateMeters (const juce::AudioBuffer<float>& buffer, int numSamples)
{
    float peakL = 0.0f;
    float peakR = 0.0f;

    const auto* left = buffer.getReadPointer (0);
    const auto* right = buffer.getNumChannels() > 1 ? buffer.getReadPointer (1) : left;

    for (int i = 0; i < numSamples; ++i)
    {
        peakL = juce::jmax (peakL, std::abs (left[i]));
        peakR = juce::jmax (peakR, std::abs (right[i]));
    }

    const float previousL = meterLevel[0].load (std::memory_order_relaxed);
    const float previousR = meterLevel[1].load (std::memory_order_relaxed);
    meterLevel[0].store (juce::jmax (peakL, previousL * 0.88f), std::memory_order_relaxed);
    meterLevel[1].store (juce::jmax (peakR, previousR * 0.88f), std::memory_order_relaxed);
}

// ---------------------------------------------------------------------------
// Actions
// ---------------------------------------------------------------------------
void ACNAAudioProcessor::captureNow()
{
    pendingCaptureSource.store (choiceOf (apvts, param::harvestSource), std::memory_order_relaxed);
    pendingCaptureSeconds.store (valueOf (apvts, param::harvestSeconds), std::memory_order_relaxed);
    captureRequested.store (true, std::memory_order_release);
    statusText = "CAPTURE ARMED";
}

void ACNAAudioProcessor::rebirthNow()
{
    pendingRebirthSeconds.store (valueOf (apvts, param::rebirthSeconds), std::memory_order_relaxed);
    rebirthRequested.store (true, std::memory_order_release);
    statusText = "REBIRTH ARMED";
}

int ACNAAudioProcessor::getNumPresets() const { return presets.getNumPresets(); }
juce::String ACNAAudioProcessor::getPresetName (int index) const { return presets.getPresetName (index); }
int ACNAAudioProcessor::getCurrentPresetIndex() const { return presets.getCurrentIndex(); }

void ACNAAudioProcessor::applyPreset (int index)
{
    presets.applyPreset (index);
    patchName = presets.getPresetName (index);
    updateDna();
    statusText = "PRESET: " + patchName;
}

void ACNAAudioProcessor::crossbreedPatch (int donorIndex, float blend)
{
    presets.crossbreed (donorIndex, blend);
    patchName = "CROSSBREED / " + presets.getPresetName (donorIndex);
    updateDna();
    statusText = "CROSSBREED " + juce::String (juce::roundToInt (blend * 100.0f)) + "%";
}

bool ACNAAudioProcessor::savePatchToFile (const juce::File& file)
{
    juce::MemoryBlock state;
    getStateInformation (state);

    juce::FileOutputStream stream (file);
    if (stream.failedToOpen())
        return false;

    stream.write (state.getData(), state.getSize());
    stream.flush();

    const auto harvestFile = materialSidecar (file, "_harvest");
    const auto rebirthFile = materialSidecar (file, "_rebirth");

    if (harvest.hasMaterial())
    {
        std::vector<float> left, right;
        int length = 0;
        harvest.copyTo (left, right, length);
        writeStereoWav (harvestFile, left, right, harvest.getSampleRate());
    }
    else
    {
        harvestFile.deleteFile();
    }

    if (rebirth.hasMaterial())
    {
        std::vector<float> left, right;
        int length = 0;
        rebirth.copyActiveTo (left, right, length);
        writeStereoWav (rebirthFile, left, right, currentSampleRate);
    }
    else
    {
        rebirthFile.deleteFile();
    }

    statusText = "PATCH + MATERIAL SAVED";
    return true;
}

bool ACNAAudioProcessor::loadPatchFromFile (const juce::File& file)
{
    juce::MemoryBlock state;
    if (! file.loadFileAsData (state) || state.getSize() == 0)
        return false;

    setStateInformation (state.getData(), (int) state.getSize());

    std::vector<float> left, right;
    double sourceRate = currentSampleRate;

    if (auto harvestFile = materialSidecar (file, "_harvest"); harvestFile.existsAsFile())
        if (readStereoWav (harvestFile, left, right, sourceRate))
            harvest.loadMaterial (left, right, sourceRate);

    if (auto rebirthFile = materialSidecar (file, "_rebirth"); rebirthFile.existsAsFile())
        if (readStereoWav (rebirthFile, left, right, sourceRate))
            rebirth.loadGeneration (left, right, sourceRate);

    statusText = "PATCH + MATERIAL LOADED";
    return true;
}

void ACNAAudioProcessor::undoEdit()
{
    if (undoManager.canUndo())
        undoManager.undo();
}

void ACNAAudioProcessor::redoEdit()
{
    if (undoManager.canRedo())
        undoManager.redo();
}

bool ACNAAudioProcessor::canUndoEdit() const { return undoManager.canUndo(); }
bool ACNAAudioProcessor::canRedoEdit() const { return undoManager.canRedo(); }

void ACNAAudioProcessor::reconstructNow()
{
    std::vector<float> left, right;
    int length = 0;
    harvest.copyTo (left, right, length);

    if (length < 1024)
    {
        statusText = "RECONSTRUCT: CAPTURE MATERIAL FIRST";
        return;
    }

    const auto result = Reconstruct::extract (left.data(), right.data(), length, currentSampleRate,
                                              valueOf (apvts, param::reconstructPitch), 12);

    if (! result.ok)
    {
        statusText = "RECONSTRUCT: LOW PERIODIC CONFIDENCE";
        return;
    }

    const int nextSlot = 1 - activeCustomTable.load (std::memory_order_acquire);
    customTables[(size_t) nextSlot] = result.table;
    activeCustomTable.store (nextSlot, std::memory_order_release);
    customTableValid.store (true, std::memory_order_release);

    if (auto* source = apvts.getParameter (param::abyssSource))
        source->setValueNotifyingHost (1.0f);

    statusText = "RECONSTRUCTED " + juce::String (result.detectedHz, 1) + " Hz / CONF "
                 + juce::String (result.confidence, 2);
    materialStatus = "MATERIAL " + juce::String ((double) length / currentSampleRate, 2) + " s / TABLE READY";
    updateDna();
}

void ACNAAudioProcessor::mutatePatch()
{
    static const char* ids[] = {
        param::abyssFrame, param::abyssFold, param::abyssDetune, param::abyssCutoff, param::abyssRes,
        param::fractureRatio, param::fractureIndex, param::fractureFeedback, param::fractureFold, param::fractureCutoff,
        param::subWave, param::subOctave, param::subGlide, param::subDrive,
        param::lfoRate, param::lfoDepth, param::msegRate, param::msegDepth,
        param::randomRate, param::randomDepth,
        param::shardPosition, param::shardSize, param::shardDensity, param::shardScatter,
        param::phantomMix, param::drive, param::ampAttack, param::ampDecay, param::ampSustain, param::ampRelease,
        param::subAttack, param::subDecay, param::subSustain, param::subRelease
    };

    const float amount = clamp01 (valueOf (apvts, param::dnaMutate));
    if (amount <= 0.001f)
        return;

    juce::Random rng;

    for (const auto* id : ids)
    {
        if (auto* parameter = apvts.getParameter (id))
        {
            const float offset = (rng.nextFloat() * 2.0f - 1.0f) * amount * 0.35f;
            const float next = juce::jlimit (0.0f, 1.0f, parameter->getValue() + offset);
            parameter->setValueNotifyingHost (next);
        }
    }

    patchName = "MUTATION / " + juce::String (juce::Time::getMillisecondCounter() % 10000);
    updateDna();
    statusText = "PATCH MUTATED";
}

void ACNAAudioProcessor::generateDna()
{
    patchName = StateManager::generateDnaName (apvts.copyState());
    updateDna();
    statusText = "DNA GENERATED";
}

void ACNAAudioProcessor::updateDna()
{
    dnaCode = StateManager::computeDnaCode (apvts.copyState());
    if (dnaCode.isEmpty())
        dnaCode = "ACNA-0000-0000-0000";
}

juce::String ACNAAudioProcessor::getDnaCode() const { return dnaCode; }
juce::String ACNAAudioProcessor::getPatchName() const { return patchName; }

juce::String ACNAAudioProcessor::getStatusText() const
{
    if (isCapturing())
        return "CAPTURING " + juce::String (juce::roundToInt (getCaptureProgress() * 100.0f)) + "%";
    if (isRebirthCapturing())
        return "REBIRTH " + juce::String (juce::roundToInt (getRebirthProgress() * 100.0f)) + "%";
    if (statusText == "CAPTURE ARMED" && harvest.hasMaterial())
        return "CAPTURE COMPLETE";
    if (statusText == "REBIRTH ARMED" && rebirth.hasMaterial())
        return "REBIRTH GEN " + juce::String (getRebirthGeneration());
    return statusText;
}

juce::String ACNAAudioProcessor::getMaterialStatus() const
{
    if (harvest.hasMaterial())
        return "MATERIAL " + juce::String ((double) harvest.getCapturedLength() / juce::jmax (1.0, harvest.getSampleRate()), 2)
               + " s / " + juce::String (juce::roundToInt (harvest.getSampleRate())) + " Hz";
    return materialStatus;
}

juce::String ACNAAudioProcessor::getGraphStatus() const
{
    std::string error;
    if (! routingGraph.validate (&error))
        return "INVALID: " + juce::String (error);
    return "VALIDATED / " + juce::String ((int) routingGraph.getConnections().size()) + " CONNECTIONS";
}

bool ACNAAudioProcessor::addRoute (const Connection& connection, juce::String& error)
{
    if (connection.kind == ConnectionKind::Fm
        && connection.to != NodeId::Abyss && connection.to != NodeId::Fracture)
    {
        error = "FM / phase destinations are ABYSS or FRACTURE.";
        return false;
    }

    if (connection.kind == ConnectionKind::Control
        && connection.to != NodeId::Abyss && connection.to != NodeId::Fracture
        && connection.to != NodeId::Mutant && connection.to != NodeId::Parasite
        && connection.to != NodeId::Void && connection.to != NodeId::Subcore)
    {
        error = "Control destinations are GENESIS engines or SUBCORE.";
        return false;
    }

    if (connection.kind == ConnectionKind::Spectral
        && connection.to != NodeId::Abyss && connection.to != NodeId::Fracture
        && connection.to != NodeId::Mutant && connection.to != NodeId::Parasite
        && connection.to != NodeId::Void)
    {
        error = "Spectral destinations are GENESIS engines.";
        return false;
    }

    std::string graphError;
    if (! routingGraph.addConnection (connection, &graphError))
    {
        error = juce::String (graphError);
        return false;
    }

    routingPublisher.publish (routingGraph);
    graphStatus = getGraphStatus();
    return true;
}

bool ACNAAudioProcessor::removeRoute (int from, int to, int kind)
{
    const bool removed = routingGraph.removeConnection ((NodeId) from, (NodeId) to, (ConnectionKind) kind);
    if (removed)
    {
        routingPublisher.publish (routingGraph);
        graphStatus = getGraphStatus();
    }
    return removed;
}

void ACNAAudioProcessor::resetRoutes()
{
    routingGraph.resetToDefault();
    routingPublisher.publish (routingGraph);
    graphStatus = getGraphStatus();
}

juce::String ACNAAudioProcessor::getRoutingSummary() const
{
    juce::String text;
    for (const auto& c : routingGraph.getConnections())
        text << getNodeName (c.from) << " > " << getNodeName (c.to) << "  (" << getConnectionKindName (c.kind) << ")\n";
    return text;
}

float ACNAAudioProcessor::getCaptureProgress() const { return harvest.getProgress(); }
bool ACNAAudioProcessor::isCapturing() const { return harvest.isCapturing(); }
int ACNAAudioProcessor::getCapturedLength() const { return harvest.getCapturedLength(); }
bool ACNAAudioProcessor::hasCapturedMaterial() const { return harvest.hasMaterial(); }
bool ACNAAudioProcessor::isRebirthCapturing() const { return rebirth.isCapturing(); }
float ACNAAudioProcessor::getRebirthProgress() const { return rebirth.getProgress(); }
bool ACNAAudioProcessor::hasRebirthMaterial() const { return rebirth.hasMaterial(); }
int ACNAAudioProcessor::getRebirthGeneration() const { return rebirth.getGeneration(); }
int ACNAAudioProcessor::getRebirthActiveSlot() const { return rebirth.getActiveSlot(); }
void ACNAAudioProcessor::previousRebirthGeneration() { rebirth.previousGeneration(); }
void ACNAAudioProcessor::nextRebirthGeneration() { rebirth.nextGeneration(); }
int ACNAAudioProcessor::getActiveVoiceCount() const { return activeVoiceDisplay.load (std::memory_order_relaxed); }

float ACNAAudioProcessor::getMeterLevel (int channel) const
{
    return meterLevel[juce::jlimit (0, 1, channel)].load (std::memory_order_relaxed);
}

float ACNAAudioProcessor::getScopeSample (int index) const
{
    return scope[(size_t) juce::jlimit (0, kScopeSize - 1, index)].load (std::memory_order_relaxed);
}

int ACNAAudioProcessor::getScopeWriteIndex() const
{
    return scopeWriteIndex.load (std::memory_order_acquire);
}

// ---------------------------------------------------------------------------
// State
// ---------------------------------------------------------------------------
juce::String ACNAAudioProcessor::serializeGraph (const AudioGraph& graph)
{
    juce::ValueTree routing ("ROUTING");
    for (const auto& c : graph.getConnections())
    {
        juce::ValueTree conn ("CONNECTION");
        conn.setProperty ("from", (int) c.from, nullptr);
        conn.setProperty ("to", (int) c.to, nullptr);
        conn.setProperty ("kind", (int) c.kind, nullptr);
        conn.setProperty ("gain", c.gain, nullptr);
        conn.setProperty ("delay", c.delaySamples, nullptr);
        routing.addChild (conn, -1, nullptr);
    }

    if (auto xml = routing.createXml())
        return xml->toString();
    return {};
}

bool ACNAAudioProcessor::deserializeGraph (const juce::String& text, AudioGraph& graph)
{
    auto xml = juce::parseXML (text);
    if (xml == nullptr)
        return false;

    auto tree = juce::ValueTree::fromXml (*xml);
    if (! tree.hasType ("ROUTING"))
        return false;

    AudioGraph loaded;
    loaded.clear();

    for (int i = 0; i < tree.getNumChildren(); ++i)
    {
        const auto child = tree.getChild (i);
        if (! child.hasType ("CONNECTION"))
            continue;

        Connection c;
        c.from = (NodeId) (int) child.getProperty ("from", 0);
        c.to = (NodeId) (int) child.getProperty ("to", 0);
        c.kind = (ConnectionKind) (int) child.getProperty ("kind", 0);
        c.gain = (float) child.getProperty ("gain", 1.0f);
        c.delaySamples = (int) child.getProperty ("delay", 0);

        if (! loaded.addConnection (c, nullptr))
            return false;
    }

    std::string error;
    if (! loaded.validate (&error))
        return false;

    graph = loaded;
    return true;
}

void ACNAAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = StateManager::createPatchState (apvts, patchName);
    dnaCode = StateManager::computeDnaCode (apvts.copyState());
    state.setProperty ("stateVersion", kStateVersion, nullptr);
    state.setProperty ("dnaCode", dnaCode, nullptr);
    state.setProperty ("routingXml", serializeGraph (routingGraph), nullptr);
    state.setProperty ("captureLength", harvest.getCapturedLength(), nullptr);
    state.setProperty ("captureSource", harvest.getSource(), nullptr);
    state.setProperty ("captureSampleRate", harvest.getSampleRate(), nullptr);
    state.setProperty ("captureHash", harvest.hasMaterial() ? juce::String (harvest.computeContentHash()) : "0", nullptr);
    state.setProperty ("captureEmbedded", false, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void ACNAAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr)
        return;

    auto state = juce::ValueTree::fromXml (*xml);
    if (! state.isValid() || ! state.hasType (apvts.state.getType()))
        return;

    if (! StateManager::applyPatchState (state, apvts))
        return;

    patchName = state.getProperty ("patchName", "INIT / PARACOSM").toString();
    dnaCode = state.getProperty ("dnaCode", "").toString();
    if (dnaCode.isEmpty())
        updateDna();
    presets.markCustom();

    const auto routing = state.getProperty ("routingXml", "").toString();
    if (routing.isNotEmpty())
    {
        AudioGraph loaded;
        if (deserializeGraph (routing, loaded))
        {
            routingGraph = loaded;
            routingPublisher.publish (routingGraph);
        }
    }

    graphStatus = getGraphStatus();
    harvest.reset();

    const int savedLength = (int) state.getProperty ("captureLength", 0);
    materialStatus = savedLength > 0
                         ? "CAPTURED MATERIAL NOT EMBEDDED (" + juce::String (savedLength) + " samples saved as metadata only)"
                         : "NO MATERIAL";

    statusText = "STATE RESTORED";
}
} // namespace acna

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new acna::ACNAAudioProcessor();
}

namespace acna
{
juce::AudioProcessorEditor* ACNAAudioProcessor::createEditor()
{
    return new ACNAAudioProcessorEditor (*this);
}
} // namespace acna
