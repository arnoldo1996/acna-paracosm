#pragma once

#include <array>
#include <atomic>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include "Core/AudioGraph.h"
#include "Core/Constants.h"
#include "Core/EventBus.h"
#include "Core/PitchBus.h"
#include "Core/PresetManager.h"
#include "Core/RoutingTable.h"
#include "Core/StateManager.h"
#include "Core/VoiceManager.h"
#include "Modulation/LFO.h"
#include "Modulation/MSEG.h"
#include "Modulation/RandomMod.h"
#include "Plugin/ParameterLayout.h"
#include "Regenesis/Harvest.h"
#include "Regenesis/Dissect.h"
#include "Regenesis/Phantom.h"
#include "Regenesis/Rebirth.h"
#include "Regenesis/Reconstruct.h"
#include "Regenesis/Shard.h"

namespace acna
{
class ACNAAudioProcessor final : public juce::AudioProcessor
{
public:
    ACNAAudioProcessor();
    ~ACNAAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "ACNA PARACOSM"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Init"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getApvts() noexcept { return apvts; }

    // ---- UI-facing actions -------------------------------------------------
    void captureNow();
    void reconstructNow();
    void rebirthNow();
    void mutatePatch();
    void generateDna();

    int getNumPresets() const;
    juce::String getPresetName (int index) const;
    int getCurrentPresetIndex() const;
    void applyPreset (int index);
    void crossbreedPatch (int donorIndex, float blend);
    bool savePatchToFile (const juce::File& file);
    bool loadPatchFromFile (const juce::File& file);
    void undoEdit();
    void redoEdit();
    bool canUndoEdit() const;
    bool canRedoEdit() const;

    // ---- UI-facing state ---------------------------------------------------
    juce::String getDnaCode() const;
    juce::String getPatchName() const;
    juce::String getStatusText() const;
    juce::String getMaterialStatus() const;
    juce::String getGraphStatus() const;
    juce::String getRoutingSummary() const;
    std::vector<Connection> getRoutingConnections() const { return routingGraph.getConnections(); }
    bool addRoute (const Connection& connection, juce::String& error);
    bool removeRoute (int from, int to, int kind);
    void resetRoutes();

    float getCaptureProgress() const;
    bool isCapturing() const;
    int getCapturedLength() const;
    bool hasCapturedMaterial() const;

    bool isRebirthCapturing() const;
    float getRebirthProgress() const;
    bool hasRebirthMaterial() const;
    int getRebirthGeneration() const;
    int getRebirthActiveSlot() const;
    void previousRebirthGeneration();
    void nextRebirthGeneration();

    int getActiveVoiceCount() const;
    float getMeterLevel (int channel) const;
    float getScopeSample (int index) const;
    int getScopeWriteIndex() const;
    float getCpuLoad() const { return cpuLoad.load (std::memory_order_relaxed); }
    double getCurrentSampleRate() const { return currentSampleRate; }

private:
    void pushMidiEvents (const juce::MidiBuffer& midi, int numSamples);
    void handleEvent (const TimedEvent& event);
    void buildSettings (int numSamples);
    void processEffects (juce::AudioBuffer<float>& buffer, int numSamples, float extraDrive, bool applyDrive);
    void publishScope (const juce::AudioBuffer<float>& buffer, int numSamples);
    void consumeCaptureRequest();
    void updateMeters (const juce::AudioBuffer<float>& buffer, int numSamples);
    void updateDna();

    static juce::String serializeGraph (const AudioGraph& graph);
    static bool deserializeGraph (const juce::String& text, AudioGraph& graph);

    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState apvts;
    PresetManager presets;

    VoiceManager voiceManager;
    EventBus eventBus;
    Lfo lfo;
    Mseg mseg;
    RandomMod randomMod;

    Wavetable factoryTable;
    std::array<Wavetable, 2> customTables;
    std::atomic<int> activeCustomTable { 0 };
    std::atomic<bool> customTableValid { false };

    Harvest harvest;
    Dissect dissect;
    Shard shard;
    Phantom phantom;
    Rebirth rebirth;
    AudioGraph routingGraph;
    RoutingPublisher routingPublisher;
    RoutingTable activeRouting;

    juce::dsp::Compressor<float> compressor;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler2x;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler4x;
    int reportedOversampling = -1;

    VoiceSettings settings;

    std::atomic<bool> captureRequested { false };
    std::atomic<int> pendingCaptureSource { 0 };
    std::atomic<float> pendingCaptureSeconds { 4.0f };
    std::atomic<bool> rebirthRequested { false };
    std::atomic<float> pendingRebirthSeconds { 4.0f };

    std::atomic<float> meterLevel[2] { { 0.0f }, { 0.0f } };
    std::array<std::atomic<float>, kScopeSize> scope {};
    std::atomic<int> scopeWriteIndex { 0 };
    std::atomic<int> activeVoiceDisplay { 0 };
    std::atomic<float> cpuLoad { 0.0f };
    int rpnMsb = 127;
    int rpnLsb = 127;

    juce::String patchName { "INIT / PARACOSM" };
    juce::String dnaCode;
    juce::String statusText { "READY" };
    juce::String materialStatus { "NO MATERIAL" };
    juce::String graphStatus { "VALIDATED" };

    double currentSampleRate = 48000.0;
    int preparedBlockSize = 512;
    bool prepared = false;
    juce::uint64 scopeCounter = 0;
    float pendingDriveMod = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ACNAAudioProcessor)
};
} // namespace acna
