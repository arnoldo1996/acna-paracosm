#include "Voice.h"

#include <cmath>

namespace acna
{
namespace
{
void addToBuffer (juce::AudioBuffer<float>& destination, const juce::AudioBuffer<float>& source,
                  float gain, int numSamples) noexcept
{
    if (gain == 0.0f || numSamples <= 0 || source.getNumSamples() < numSamples)
        return;

    auto* dl = destination.getWritePointer (0);
    auto* dr = destination.getWritePointer (1);
    const auto* sl = source.getReadPointer (0);
    const auto* sr = source.getReadPointer (1);

    for (int i = 0; i < numSamples; ++i)
    {
        dl[i] += sl[i] * gain;
        dr[i] += sr[i] * gain;
    }
}
} // namespace

void Voice::prepare (double newSampleRate, int maximumBlockSize, int slotIndex, PitchBus* bus)
{
    slot = slotIndex;
    pitchBus = bus;
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 48000.0;

    abyss.prepare (sampleRate, maximumBlockSize);
    fracture.prepare (sampleRate, maximumBlockSize);
    mutant.prepare (sampleRate, maximumBlockSize);
    parasite.prepare (sampleRate, maximumBlockSize);
    voidEngine.prepare (sampleRate, maximumBlockSize);
    sub.prepare (sampleRate);
    ampEnvelope.prepare (sampleRate);

    const int maxSamples = juce::jmax (1, maximumBlockSize);
    auto prepareBuffer = [maxSamples] (juce::AudioBuffer<float>& buffer, int channels = 2) {
        buffer.setSize (channels, maxSamples, false, false, true);
        buffer.clear();
    };

    prepareBuffer (abyssBuffer);
    prepareBuffer (fractureBuffer);
    prepareBuffer (mutantBuffer);
    prepareBuffer (parasiteBuffer);
    prepareBuffer (voidBuffer);
    prepareBuffer (routedBuffer);
    prepareBuffer (modBuffer, 1);
    prepareBuffer (fmFractureBuffer, 1);
    prepareBuffer (subBuffer);

    abyssHistory.prepare (maxSamples);
    fractureHistory.prepare (maxSamples);
    mutantHistory.prepare (maxSamples);
    parasiteHistory.prepare (maxSamples);
    voidHistory.prepare (maxSamples);
    subHistory.prepare (maxSamples);

    prepareBuffer (inAbyss);
    prepareBuffer (inFracture);
    prepareBuffer (inMutant);
    prepareBuffer (inParasite);
    prepareBuffer (inVoid);

    reset();
}

void Voice::reset()
{
    abyss.reset();
    fracture.reset();
    mutant.reset();
    parasite.reset();
    voidEngine.reset();
    sub.reset();
    ampEnvelope.reset();

    auto clearBuffer = [] (juce::AudioBuffer<float>& buffer) {
        if (buffer.getNumSamples() > 0)
            buffer.clear();
    };

    clearBuffer (abyssBuffer);
    clearBuffer (fractureBuffer);
    clearBuffer (mutantBuffer);
    clearBuffer (parasiteBuffer);
    clearBuffer (voidBuffer);
    clearBuffer (routedBuffer);
    clearBuffer (modBuffer);
    clearBuffer (fmFractureBuffer);
    clearBuffer (subBuffer);
    abyssHistory.clear();
    fractureHistory.clear();
    mutantHistory.clear();
    parasiteHistory.clear();
    voidHistory.clear();
    subHistory.clear();
    clearBuffer (inAbyss);
    clearBuffer (inFracture);
    clearBuffer (inMutant);
    clearBuffer (inParasite);
    clearBuffer (inVoid);

    note = 60;
    velocity = 1.0f;
    currentMidiNote = 60.0f;
    gate = false;
    startOrder = 0;
    lastSubWave = lastSubOctave = -999;
    lastSubPitchOffset = -999.0f;

    if (pitchBus != nullptr)
        pitchBus->setGate (slot, false);
}

void Voice::start (int midiNote, float newVelocity, bool legato, const VoiceSettings& settings)
{
    note = midiNote;
    velocity = newVelocity;
    gate = true;

    const auto busSlot = pitchBus != nullptr ? pitchBus->getSlot (slot) : PitchBus::Slot {};
    const float busNote = busSlot.active ? (float) busSlot.midiNote : (float) midiNote;

    if (! legato || ! ampEnvelope.isActive())
        currentMidiNote = busNote;

    ampEnvelope.setParameters (settings.ampAttack, settings.ampDecay, settings.ampSustain, settings.ampRelease);

    if (! legato)
    {
        abyss.noteOn (midiNote, newVelocity);
        fracture.noteOn (midiNote, newVelocity);
        mutant.noteOn (midiNote, newVelocity);
        parasite.noteOn (midiNote, newVelocity);
        voidEngine.noteOn (midiNote, newVelocity);
        ampEnvelope.noteOn();
        sub.noteOn (midiNote, newVelocity, false);

        inAbyss.clear();
        inFracture.clear();
        inMutant.clear();
        inParasite.clear();
        inVoid.clear();
        abyssHistory.clear();
        fractureHistory.clear();
        mutantHistory.clear();
        parasiteHistory.clear();
        voidHistory.clear();
        subHistory.clear();
        modBuffer.clear();
        fmFractureBuffer.clear();
    }
    else
    {
        sub.setTargetNote (busNote + 12.0f * (float) settings.subOctave + settings.subPitchOffset);
    }

    lastSubWave = -999;
    lastSubOctave = -999;
}

void Voice::release()
{
    gate = false;
    ampEnvelope.noteOff();
    sub.noteOff();

    if (pitchBus != nullptr)
        pitchBus->setGate (slot, false);
}

void Voice::releaseSub()
{
    sub.allNotesOff();
}

void Voice::kill()
{
    gate = false;
    ampEnvelope.reset();
    sub.reset();
    abyss.reset();
    fracture.reset();
    mutant.reset();
    parasite.reset();
    voidEngine.reset();

    if (pitchBus != nullptr)
        pitchBus->setGate (slot, false);
}

bool Voice::isActive() const noexcept
{
    return ampEnvelope.isActive() || sub.isActive();
}

void Voice::render (juce::AudioBuffer<float>& output, int startSample, int numSamples,
                    const VoiceSettings& baseSettings, const RoutingTable& routing, bool includeSub)
{
    if (numSamples <= 0)
        return;

    VoiceSettings settings = baseSettings;

    const auto busSlot = pitchBus != nullptr ? pitchBus->getSlot (slot) : PitchBus::Slot {};
    const float bend = juce::jlimit (-1.0f, 1.0f,
                                     (pitchBus != nullptr ? pitchBus->getBendNormalised() : 0.0f)
                                         + busSlot.bendNormalised);
    const float upperBendRange = pitchBus != nullptr ? pitchBus->getUpperBendRange() : 2.0f;
    const float expressionGain = 1.0f + busSlot.pressure * 0.30f;
    const float timbreOffset = (busSlot.timbre - 0.5f) * 4.0f;

    const float targetNote = (float) (busSlot.active ? busSlot.midiNote : note) + bend * upperBendRange;
    const float blockCoeff = settings.glideTime <= 0.0001f
                                 ? 1.0f
                                 : 1.0f - std::exp (-(float) numSamples / (settings.glideTime * (float) sampleRate));
    currentMidiNote += (targetNote - currentMidiNote) * blockCoeff;

    abyss.setSettings (settings);
    fracture.setSettings (settings);
    mutant.setSettings (settings);
    parasite.setSettings (settings);
    voidEngine.setSettings (settings);
    abyss.setPitch (currentMidiNote);
    fracture.setPitch (currentMidiNote);
    mutant.setPitch (currentMidiNote);
    parasite.setPitch (currentMidiNote);
    voidEngine.setPitch (currentMidiNote);

    inAbyss.clear (0, numSamples);
    inFracture.clear (0, numSamples);
    inMutant.clear (0, numSamples);
    inParasite.clear (0, numSamples);
    inVoid.clear (0, numSamples);

    auto delayFor = [] (const RouteEdge& edge) {
        return juce::jlimit (1, 4, edge.delaySamples > 0 ? edge.delaySamples : 1);
    };

    auto previousFor = [&] (int node, int delayBlocks) -> const juce::AudioBuffer<float>* {
        switch ((NodeId) node)
        {
            case NodeId::Abyss: return &abyssHistory.at (delayBlocks);
            case NodeId::Fracture: return &fractureHistory.at (delayBlocks);
            case NodeId::Mutant: return &mutantHistory.at (delayBlocks);
            case NodeId::Parasite: return &parasiteHistory.at (delayBlocks);
            case NodeId::Void: return &voidHistory.at (delayBlocks);
            case NodeId::Subcore: return &subHistory.at (delayBlocks);
            default: return nullptr;
        }
    };

    auto currentFor = [&] (int node) -> const juce::AudioBuffer<float>* {
        switch ((NodeId) node)
        {
            case NodeId::Abyss: return &abyssBuffer;
            case NodeId::Fracture: return &fractureBuffer;
            case NodeId::Mutant: return &mutantBuffer;
            case NodeId::Parasite: return &parasiteBuffer;
            case NodeId::Void: return &voidBuffer;
            case NodeId::Subcore: return &subBuffer;
            default: return nullptr;
        }
    };

    // Inter-engine audio uses the previous block. This makes every graph route
    // safe (including cycles) while keeping feedback explicit and delayed.
    for (int e = 0; e < routing.count; ++e)
    {
        const auto& edge = routing.edges[e];
        if (edge.kind != (int) ConnectionKind::Audio && edge.kind != (int) ConnectionKind::Feedback)
            continue;

        const auto* source = previousFor (edge.from, delayFor (edge));
        if (source == nullptr)
            continue;

        juce::AudioBuffer<float>* destination = nullptr;
        switch ((NodeId) edge.to)
        {
            case NodeId::Abyss: destination = &inAbyss; break;
            case NodeId::Fracture: destination = &inFracture; break;
            case NodeId::Mutant: destination = &inMutant; break;
            case NodeId::Parasite: destination = &inParasite; break;
            case NodeId::Void: destination = &inVoid; break;
            default: break;
        }

        if (destination != nullptr)
            addToBuffer (*destination, *source, edge.gain, numSamples);
    }

    // Legacy cross-mod macros still add the previous ABYSS block to FRACTURE.
    if (settings.abyssToFracture > 0.0001f)
        addToBuffer (inFracture, abyssHistory.at (1), settings.abyssToFracture, numSamples);

    modBuffer.clear (0, numSamples);
    fmFractureBuffer.clear (0, numSamples);
    bool graphAbyssFm = false;

    // Control-rate edges: source envelope modulates a destination parameter.
    float ctrlAbyssOct = 0.0f, ctrlFractureIndex = 0.0f, ctrlMutantOct = 0.0f;
    float ctrlParasiteFeedback = 0.0f, ctrlVoidOct = 0.0f, ctrlSubPitch = 0.0f;

    for (int e = 0; e < routing.count; ++e)
    {
        const auto& edge = routing.edges[e];
        if (edge.kind != (int) ConnectionKind::Control)
            continue;

        const auto* source = previousFor (edge.from, delayFor (edge));
        if (source == nullptr)
            continue;

        const auto* l = source->getReadPointer (0);
        float energy = 0.0f;
        for (int i = 0; i < numSamples; ++i)
            energy += l[i] * l[i];
        const float level = std::sqrt (energy / (float) juce::jmax (1, numSamples));
        const float amount = juce::jlimit (0.0f, 2.0f, level * edge.gain * 4.0f);

        switch ((NodeId) edge.to)
        {
            case NodeId::Abyss: ctrlAbyssOct += amount; break;
            case NodeId::Fracture: ctrlFractureIndex += amount; break;
            case NodeId::Mutant: ctrlMutantOct += amount; break;
            case NodeId::Parasite: ctrlParasiteFeedback += amount * 0.5f; break;
            case NodeId::Void: ctrlVoidOct += amount; break;
            case NodeId::Subcore: ctrlSubPitch += amount * 12.0f; break;
            default: break;
        }
    }

    settings.abyssCutoff = juce::jlimit (30.0f, 20000.0f,
                                         settings.abyssCutoff * std::pow (2.0f, ctrlAbyssOct));
    settings.fractureIndex = juce::jlimit (0.0f, 10.0f, settings.fractureIndex + ctrlFractureIndex * 5.0f);
    settings.mutantCutoff = juce::jlimit (40.0f, 18000.0f,
                                          settings.mutantCutoff * std::pow (2.0f, ctrlMutantOct));
    settings.parasiteFeedback = juce::jlimit (0.0f, 0.95f, settings.parasiteFeedback + ctrlParasiteFeedback * 0.4f);
    settings.voidCutoff = juce::jlimit (100.0f, 18000.0f,
                                        settings.voidCutoff * std::pow (2.0f, ctrlVoidOct));
    settings.subPitchOffset = juce::jlimit (-24.0f, 24.0f, settings.subPitchOffset + ctrlSubPitch);

    // Spectral-tilt edges: brightness of the delayed source opens the destination.
    float specAbyssFrame = 0.0f, specFractureFold = 0.0f, specMutantOct = 0.0f;
    float specParasiteOct = 0.0f, specVoidOct = 0.0f;

    for (int e = 0; e < routing.count; ++e)
    {
        const auto& edge = routing.edges[e];
        if (edge.kind != (int) ConnectionKind::Spectral)
            continue;

        const auto* source = previousFor (edge.from, delayFor (edge));
        if (source == nullptr)
            continue;

        const auto* l = source->getReadPointer (0);
        float difference = 0.0f;
        float magnitude = 0.0f;
        float previous = 0.0f;
        for (int i = 0; i < numSamples; ++i)
        {
            difference += std::abs (l[i] - previous);
            magnitude += std::abs (l[i]);
            previous = l[i];
        }

        const float tilt = juce::jlimit (0.0f, 1.0f, (difference / (magnitude + 1.0e-5f)) * edge.gain * 0.6f);

        switch ((NodeId) edge.to)
        {
            case NodeId::Abyss: specAbyssFrame += tilt * 0.5f; break;
            case NodeId::Fracture: specFractureFold += tilt * 0.5f; break;
            case NodeId::Mutant: specMutantOct += tilt * 1.5f; break;
            case NodeId::Parasite: specParasiteOct += tilt * 1.5f; break;
            case NodeId::Void: specVoidOct += tilt * 1.5f; break;
            default: break;
        }
    }

    settings.abyssFrame = juce::jlimit (0.0f, 1.0f, settings.abyssFrame + specAbyssFrame);
    settings.fractureFold = juce::jlimit (0.0f, 1.0f, settings.fractureFold + specFractureFold);
    settings.mutantCutoff = juce::jlimit (40.0f, 18000.0f,
                                          settings.mutantCutoff * std::pow (2.0f, specMutantOct));
    settings.parasiteCutoff = juce::jlimit (100.0f, 12000.0f,
                                            settings.parasiteCutoff * std::pow (2.0f, specParasiteOct));
    settings.voidCutoff = juce::jlimit (100.0f, 18000.0f,
                                        settings.voidCutoff * std::pow (2.0f, specVoidOct));

    // Per-note MPE timbre: move the upper spectrum without touching SUBCORE pitch.
    const float timbreOctaves = timbreOffset * 0.5f;
    settings.abyssFrame = juce::jlimit (0.0f, 1.0f, settings.abyssFrame + timbreOffset * 0.12f);
    settings.abyssCutoff = juce::jlimit (30.0f, 20000.0f,
                                         settings.abyssCutoff * std::pow (2.0f, timbreOctaves));
    settings.fractureCutoff = juce::jlimit (100.0f, 18000.0f,
                                            settings.fractureCutoff * std::pow (2.0f, timbreOctaves));
    settings.mutantCutoff = juce::jlimit (40.0f, 18000.0f,
                                          settings.mutantCutoff * std::pow (2.0f, timbreOctaves));
    settings.parasiteCutoff = juce::jlimit (100.0f, 12000.0f,
                                            settings.parasiteCutoff * std::pow (2.0f, timbreOctaves));
    settings.voidCutoff = juce::jlimit (100.0f, 18000.0f,
                                        settings.voidCutoff * std::pow (2.0f, timbreOctaves));

    for (int e = 0; e < routing.count; ++e)
    {
        const auto& edge = routing.edges[e];
        if (edge.kind != (int) ConnectionKind::Fm)
            continue;

        const auto* source = previousFor (edge.from, delayFor (edge));
        if (source == nullptr)
            continue;

        if ((NodeId) edge.to == NodeId::Abyss)
        {
            const auto* sL = source->getReadPointer (0);
            auto* mod = modBuffer.getWritePointer (0);
            for (int i = 0; i < numSamples; ++i)
                mod[i] += sL[i] * edge.gain;
            graphAbyssFm = true;
        }
        else if ((NodeId) edge.to == NodeId::Fracture)
        {
            const auto* sL = source->getReadPointer (0);
            auto* mod = fmFractureBuffer.getWritePointer (0);
            for (int i = 0; i < numSamples; ++i)
                mod[i] += sL[i] * edge.gain;
        }
    }

    abyss.setAudioInput (inAbyss.getReadPointer (0), inAbyss.getReadPointer (1));
    fracture.setAudioInput (inFracture.getReadPointer (0), inFracture.getReadPointer (1));
    mutant.setAudioInput (inMutant.getReadPointer (0), inMutant.getReadPointer (1));
    parasite.setAudioInput (inParasite.getReadPointer (0), inParasite.getReadPointer (1));
    voidEngine.setAudioInput (inVoid.getReadPointer (0), inVoid.getReadPointer (1));

    fractureBuffer.clear (0, numSamples);
    fracture.setInputGain (0.0f);
    fracture.setPhaseModInput (fmFractureBuffer.getReadPointer (0), 0.35f);
    fracture.renderWithInput (fractureBuffer.getWritePointer (0), fractureBuffer.getWritePointer (1),
                              nullptr, numSamples);

    abyss.setPhaseModDepth (0.35f);
    const bool hasMacroFm = settings.fractureToAbyssFm > 0.0001f || settings.routeFeedback > 0.0001f;
    if (hasMacroFm)
    {
        auto* mod = modBuffer.getWritePointer (0);
        const auto* fL = fractureBuffer.getReadPointer (0);
        const auto* dL = abyssHistory.at (1).getReadPointer (0);
        for (int i = 0; i < numSamples; ++i)
            mod[i] += fL[i] * settings.fractureToAbyssFm + dL[i] * settings.routeFeedback;
    }

    const bool hasFm = graphAbyssFm || hasMacroFm;
    abyssBuffer.clear (0, numSamples);
    abyss.renderWithPhaseMod (abyssBuffer.getWritePointer (0), abyssBuffer.getWritePointer (1),
                              hasFm ? modBuffer.getReadPointer (0) : nullptr, numSamples);

    mutantBuffer.clear (0, numSamples);
    parasiteBuffer.clear (0, numSamples);
    voidBuffer.clear (0, numSamples);
    mutant.render (mutantBuffer.getWritePointer (0), mutantBuffer.getWritePointer (1), numSamples);
    parasite.render (parasiteBuffer.getWritePointer (0), parasiteBuffer.getWritePointer (1), numSamples);
    voidEngine.render (voidBuffer.getWritePointer (0), voidBuffer.getWritePointer (1), numSamples);

    // SUBCORE runs its own envelope and is excluded from the upper amp envelope.
    if (sub.isActive())
    {
        sub.setBendNormalised (bend);
        sub.setEnvelope (settings.subAttack, settings.subDecay, settings.subSustain, settings.subRelease);
        sub.setWaveform (settings.subWave);
        sub.setDrive (settings.subDrive);
        sub.setBendRange (settings.subBendRange);
        sub.setGlideSeconds (settings.subGlide);
        sub.setPhaseReset (settings.subPhaseReset);

        if (settings.subWave != lastSubWave)
        {
            sub.setWaveform (settings.subWave);
            lastSubWave = settings.subWave;
        }
        if (settings.subOctave != lastSubOctave)
        {
            sub.setOctave (settings.subOctave);
            lastSubOctave = settings.subOctave;
        }
        if (settings.subPitchOffset != lastSubPitchOffset)
        {
            sub.setPitchOffset (settings.subPitchOffset);
            lastSubPitchOffset = settings.subPitchOffset;
        }
        if (settings.subFollowPitch != lastSubFollowPitch
            || settings.subFollowGate != lastSubFollowGate
            || settings.subFollowBend != lastSubFollowBend)
        {
            sub.setFollow (settings.subFollowPitch, settings.subFollowGate, settings.subFollowBend);
            lastSubFollowPitch = settings.subFollowPitch;
            lastSubFollowGate = settings.subFollowGate;
            lastSubFollowBend = settings.subFollowBend;
        }

        const float subTarget = (settings.subFollowPitch ? (float) busSlot.midiNote : 60.0f)
                                + 12.0f * (float) settings.subOctave + settings.subPitchOffset;
        sub.setTargetNote (subTarget);

        auto* subL = subBuffer.getWritePointer (0);
        auto* subR = subBuffer.getWritePointer (1);
        sub.render (subL, subR, numSamples, ! settings.subMono);

        const float subGain = includeSub ? settings.subLevel : 0.0f;
        for (int i = 0; i < numSamples; ++i)
        {
            subL[i] *= subGain;
            subR[i] *= subGain;
        }
    }
    else
    {
        subBuffer.clear (0, numSamples);
    }

    // Sum current (or previous for feedback) engine outputs into the routed bus.
    routedBuffer.clear (0, numSamples);
    float subDirectGain = 0.0f;
    float subFeedbackGain = 0.0f;

    for (int e = 0; e < routing.count; ++e)
    {
        const auto& edge = routing.edges[e];
        if ((NodeId) edge.to != NodeId::Output)
            continue;

        if (edge.kind != (int) ConnectionKind::Audio && edge.kind != (int) ConnectionKind::Feedback)
            continue;

        if ((NodeId) edge.from == NodeId::Subcore)
        {
            if (edge.kind == (int) ConnectionKind::Feedback)
                subFeedbackGain += edge.gain;
            else
                subDirectGain += edge.gain;
            continue;
        }

        const auto* source = (edge.kind == (int) ConnectionKind::Feedback || edge.delaySamples > 1)
                                 ? previousFor (edge.from, delayFor (edge))
                                 : currentFor (edge.from);
        if (source != nullptr)
            addToBuffer (routedBuffer, *source, edge.gain, numSamples);
    }

    auto* outL = output.getWritePointer (0, startSample);
    auto* outR = output.getNumChannels() > 1 ? output.getWritePointer (1, startSample) : outL;
    const auto* rL = routedBuffer.getReadPointer (0);
    const auto* rR = routedBuffer.getReadPointer (1);

    for (int i = 0; i < numSamples; ++i)
    {
        const float env = ampEnvelope.next();
        const float subLOut = subBuffer.getSample (0, i) * subDirectGain
                              + subHistory.at (1).getSample (0, i) * subFeedbackGain;
        const float subROut = subBuffer.getSample (1, i) * subDirectGain
                              + subHistory.at (1).getSample (1, i) * subFeedbackGain;
        outL[i] += rL[i] * env * expressionGain + subLOut * expressionGain;
        if (outR != outL)
            outR[i] += rR[i] * env * expressionGain + subROut * expressionGain;
    }

    abyssHistory.push (abyssBuffer, numSamples);
    fractureHistory.push (fractureBuffer, numSamples);
    mutantHistory.push (mutantBuffer, numSamples);
    parasiteHistory.push (parasiteBuffer, numSamples);
    voidHistory.push (voidBuffer, numSamples);
    subHistory.push (subBuffer, numSamples);
}
} // namespace acna
