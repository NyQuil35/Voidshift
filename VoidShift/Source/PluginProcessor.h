#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <atomic>
#include <vector>
#include "signalsmith-stretch/signalsmith-stretch.h"

class VoidShiftProcessor : public juce::AudioProcessor
{
public:
    VoidShiftProcessor();
    ~VoidShiftProcessor() override = default;

    // ---- AudioProcessor ----
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "VoidShift"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- parameter helpers shared with the editor ----
    static float bitsFromParam (float crush)  { return 16.0f - 13.0f * crush; }
    static int   holdFromParam (float decim)  { return 1 + (int) (decim * decim * 31.0f + 0.5f); }

    juce::AudioProcessorValueTreeState apvts;

    // ---- data for the editor's visuals (written on the audio thread) ----
    static constexpr int scopeSize = 1024;          // must be a power of two
    std::array<std::atomic<float>, scopeSize> scope;
    std::atomic<int>   scopeWrite { 0 };
    std::atomic<float> outPeak[2];
    std::atomic<int>   stepModes[16];               // 0 = none, 1 stutter, 2 reverse, 3 tape, 4 gate
    std::atomic<int>   currentStep { 0 };
    std::atomic<int>   triggerCount { 0 };
    std::atomic<float> latencyMs { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    void processChunk (juce::AudioBuffer<float>& io, int n);
    void onStep (long long stepIndex, int stepLen);
    void startGlitch (int mode, int stepLen, int lenSamples);
    float readGlitch (int ch) const;
    float crushSample (int ch, float x);

    uint32_t nextRand() noexcept;
    float    rnd01() noexcept;

    int wrapG (long long i) const noexcept
    {
        long long m = i % (long long) gLen;
        if (m < 0) m += gLen;
        return (int) m;
    }

    // parameters
    std::atomic<float>* pPitch   = nullptr;
    std::atomic<float>* pFormant = nullptr;
    std::atomic<float>* pMix     = nullptr;
    std::atomic<float>* pChance  = nullptr;
    std::atomic<float>* pRate    = nullptr;
    std::atomic<float>* pStutter = nullptr;
    std::atomic<float>* pReverse = nullptr;
    std::atomic<float>* pTape    = nullptr;
    std::atomic<float>* pGate    = nullptr;
    std::atomic<float>* pCrush   = nullptr;
    std::atomic<float>* pDecim   = nullptr;
    std::atomic<float>* pGain    = nullptr;

    // pitch engine
    signalsmith::stretch::SignalsmithStretch<float> stretch;
    juce::AudioBuffer<float> wetBuf;
    int    numCh      = 2;
    int    latency    = 0;
    double sampleRate = 44100.0;
    float  pitchSm    = -12.0f;
    float  formantSm  = 0.0f;

    // dry path delay (to line up with the latency of the pitch engine)
    std::vector<float> dryRing[2];
    int dryRingSize = 1;
    int dryW        = 0;

    // glitch engine
    std::vector<float> gbuf[2];
    int    gLen    = 1;
    int    gW      = 0;
    bool   gActive = false;
    int    gMode   = 0;
    int    gRemain = 0;
    int    gTotal  = 1;
    int    gPhase  = 0;
    int    gSliceLen  = 1;
    int    gLoopStart = 0;
    long long gRevStart = 0;
    double gReadPos = 0.0;
    float  env      = 0.0f;
    float  envCoef  = 0.01f;

    // transport / step clock
    double beatPos        = 0.0;
    double beatsPerSample = 0.0;
    double stepBeats      = 0.25;
    long long lastStep    = -1000000000LL;

    // per-block snapshot
    float chanceP = 0.0f;
    bool  modeOn[4] = { true, true, true, true };
    float crushLevels = 0.0f;
    bool  crushOn = false;
    int   decimHold = 1;
    float held[2] = { 0.0f, 0.0f };
    int   holdCount[2] = { 0, 0 };
    float tapeRate = 1.0f;
    float tapeGain = 1.0f;

    int      scopeCounter = 0;
    int      scopeW = 0;
    uint32_t rngState = 0x9E3779B9u;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoidShiftProcessor)
};
