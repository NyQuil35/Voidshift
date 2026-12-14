#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    // step length in beats for: 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32
    const double kStepBeats[6] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };

    inline float softClip (float x) noexcept
    {
        const float a = std::abs (x);
        if (a < 0.8f) return x;
        const float y = 0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f);
        return x < 0.0f ? -y : y;
    }
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout VoidShiftProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "pitch", 1 },   "Pitch",
                 NormalisableRange<float> (-24.0f, 12.0f, 0.01f), -12.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "formant", 1 }, "Formant",
                 NormalisableRange<float> (-12.0f, 12.0f, 0.01f), -4.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 },     "Mix",
                 NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "chance", 1 },  "Glitch Chance",
                 NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.35f));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "rate", 1 },   "Glitch Rate",
                 StringArray { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }, 3));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "stutter", 1 },  "Stutter", true));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "reverse", 1 },  "Reverse", true));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "tape", 1 },     "Tape Stop", true));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "gate", 1 },     "Gate", false));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "crush", 1 },   "Crush",
                 NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "decim", 1 },   "Decimate",
                 NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "gain", 1 },    "Output",
                 NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f));

    return { p.begin(), p.end() };
}

//==============================================================================
VoidShiftProcessor::VoidShiftProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VOIDSHIFT_STATE", createLayout())
{
    pPitch   = apvts.getRawParameterValue ("pitch");
    pFormant = apvts.getRawParameterValue ("formant");
    pMix     = apvts.getRawParameterValue ("mix");
    pChance  = apvts.getRawParameterValue ("chance");
    pRate    = apvts.getRawParameterValue ("rate");
    pStutter = apvts.getRawParameterValue ("stutter");
    pReverse = apvts.getRawParameterValue ("reverse");
    pTape    = apvts.getRawParameterValue ("tape");
    pGate    = apvts.getRawParameterValue ("gate");
    pCrush   = apvts.getRawParameterValue ("crush");
    pDecim   = apvts.getRawParameterValue ("decim");
    pGain    = apvts.getRawParameterValue ("gain");

    for (auto& s : scope) s.store (0.0f);
    for (auto& s : stepModes) s.store (0);
    outPeak[0].store (0.0f);
    outPeak[1].store (0.0f);
}

bool VoidShiftProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    if (in != out) return false;
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void VoidShiftProcessor::prepareToPlay (double sr, int samplesPerBlock)
{
    sampleRate = sr;
    numCh = juce::jlimit (1, 2, getTotalNumInputChannels());

    stretch.presetDefault (numCh, (float) sr);
    stretch.reset();
    latency = stretch.inputLatency() + stretch.outputLatency();
    setLatencySamples (latency);
    latencyMs.store ((float) (1000.0 * latency / sr));

    wetBuf.setSize (numCh, juce::jmax (1, samplesPerBlock), false, false, true);
    wetBuf.clear();

    dryRingSize = latency + 1;
    for (int c = 0; c < 2; ++c)
        dryRing[c].assign ((size_t) dryRingSize, 0.0f);
    dryW = 0;

    gLen = (int) (sr * 4.0) + 1;
    for (int c = 0; c < 2; ++c)
        gbuf[c].assign ((size_t) gLen, 0.0f);
    gW = 0;
    gActive = false;
    env = 0.0f;
    envCoef = 1.0f - std::exp (-1.0f / (float) (0.002 * sr));
    lastStep = -1000000000LL;
    beatPos = 0.0;
    held[0] = held[1] = 0.0f;
    holdCount[0] = holdCount[1] = 0;

    pitchSm   = pPitch->load();
    formantSm = pFormant->load();
}

//==============================================================================
uint32_t VoidShiftProcessor::nextRand() noexcept
{
    rngState ^= rngState << 13;
    rngState ^= rngState >> 17;
    rngState ^= rngState << 5;
    return rngState;
}

float VoidShiftProcessor::rnd01() noexcept
{
    return (float) (nextRand() >> 8) * (1.0f / 16777216.0f);
}

//==============================================================================
void VoidShiftProcessor::startGlitch (int mode, int stepLen, int lenSamples)
{
    gMode   = mode;
    gActive = true;
    gRemain = lenSamples;
    gTotal  = juce::jmax (1, lenSamples);
    gPhase  = 0;

    switch (mode)
    {
        case 1: // stutter: loop a short slice of what was just played
        {
            static const int divs[4] = { 1, 2, 4, 8 };
            const int slice = stepLen / divs[nextRand() % 4];
            gSliceLen  = juce::jlimit (64, gLen - 1, slice);
            gLoopStart = wrapG ((long long) gW - gSliceLen);
            break;
        }
        case 2: // reverse: play the last chunk backwards
            gSliceLen = juce::jlimit (64, gLen - 1, lenSamples);
            gRevStart = gW;
            break;
        case 3: // tape stop
            gReadPos = (double) gW;
            break;
        default:
            break;
    }
}

void VoidShiftProcessor::onStep (long long idx, int stepLen)
{
    const int disp = (int) (((idx % 16) + 16) % 16);
    currentStep.store (disp);

    int shown = 0;
    if (gActive)
    {
        shown = gMode; // a longer glitch is still running
    }
    else if (chanceP > 0.0f && rnd01() < chanceP)
    {
        int modes[4];
        int count = 0;
        for (int m = 0; m < 4; ++m)
            if (modeOn[m]) modes[count++] = m + 1;

        if (count > 0)
        {
            const int mode = modes[nextRand() % (uint32_t) count];
            int len = stepLen * (rnd01() < 0.25f ? 2 : 1);
            len = juce::jlimit (256, gLen - 1024, len);
            startGlitch (mode, stepLen, len);
            shown = mode;
            triggerCount.fetch_add (1);
        }
    }
    stepModes[disp].store (shown);
}

float VoidShiftProcessor::readGlitch (int ch) const
{
    const auto& b = gbuf[ch];
    switch (gMode)
    {
        case 1:
            return b[(size_t) wrapG ((long long) gLoopStart + (gPhase % gSliceLen))];
        case 2:
            return b[(size_t) wrapG (gRevStart - (gPhase % gSliceLen))];
        case 3:
        {
            const long long i0 = (long long) std::floor (gReadPos);
            const float frac = (float) (gReadPos - (double) i0);
            const float a = b[(size_t) wrapG (i0)];
            const float c = b[(size_t) wrapG (i0 + 1)];
            return (a + (c - a) * frac) * tapeGain;
        }
        default:
            return 0.0f;
    }
}

float VoidShiftProcessor::crushSample (int ch, float x)
{
    if (decimHold > 1)
    {
        if (holdCount[ch] == 0) held[ch] = x;
        holdCount[ch] = (holdCount[ch] + 1) % decimHold;
        x = held[ch];
    }
    if (crushOn)
        x = std::round (x * crushLevels) / crushLevels;
    return x;
}

//==============================================================================
void VoidShiftProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int total = buffer.getNumSamples();
    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, total);

    if (buffer.getNumChannels() < numCh || gLen < 2)
        return;

    // --- transport info (FL Studio provides tempo and position) ---
    double bpm = 120.0, ppq = 0.0;
    bool playing = false, havePpq = false;
    if (auto* ph = getPlayHead())
    {
        if (auto info = ph->getPosition())
        {
            if (auto b = info->getBpm()) bpm = *b;
            playing = info->getIsPlaying();
            if (auto p = info->getPpqPosition()) { ppq = *p; havePpq = true; }
        }
    }
    if (bpm < 20.0 || bpm > 400.0) bpm = 120.0;
    beatsPerSample = bpm / 60.0 / sampleRate;

    // --- parameter snapshot ---
    const int rateIdx = juce::jlimit (0, 5, (int) std::lround (pRate->load()));
    stepBeats = kStepBeats[rateIdx];
    chanceP   = pChance->load();
    modeOn[0] = pStutter->load() > 0.5f;
    modeOn[1] = pReverse->load() > 0.5f;
    modeOn[2] = pTape->load()    > 0.5f;
    modeOn[3] = pGate->load()    > 0.5f;

    const float crushP = pCrush->load();
    crushOn     = crushP > 0.001f;
    crushLevels = std::pow (2.0f, bitsFromParam (crushP) - 1.0f);
    decimHold   = holdFromParam (pDecim->load());

    pitchSm   += (pPitch->load()   - pitchSm)   * 0.4f;
    formantSm += (pFormant->load() - formantSm) * 0.4f;

    int pos = 0;
    while (pos < total)
    {
        const int n = juce::jmin (total - pos, wetBuf.getNumSamples());
        juce::AudioBuffer<float> sub (buffer.getArrayOfWritePointers(), numCh, pos, n);
        if (playing && havePpq)
            beatPos = ppq + (double) pos * beatsPerSample;
        processChunk (sub, n);
        pos += n;
    }
}

void VoidShiftProcessor::processChunk (juce::AudioBuffer<float>& io, int n)
{
    // 1) pitch / formant engine -> wetBuf
    const float* ins[2]  = { nullptr, nullptr };
    float*       outs[2] = { nullptr, nullptr };
    for (int c = 0; c < numCh; ++c)
    {
        ins[c]  = io.getReadPointer (c);
        outs[c] = wetBuf.getWritePointer (c);
    }

    stretch.setTransposeSemitones (pitchSm);
    stretch.setFormantSemitones (formantSm, true); // absolute formant shift, 0 = natural voice
    stretch.process (ins, n, outs, n);

    // 2) glitch + mix, per sample
    const float mix  = pMix->load();
    const float gain = juce::Decibels::decibelsToGain (pGain->load());
    const int stepLen = juce::jmax (256, (int) (stepBeats / beatsPerSample));

    float peak[2] = { 0.0f, 0.0f };

    for (int i = 0; i < n; ++i)
    {
        // step clock
        const long long idx = (long long) std::floor (beatPos / stepBeats);
        if (idx != lastStep)
        {
            lastStep = idx;
            onStep (idx, stepLen);
        }
        beatPos += beatsPerSample;

        // glitch envelope
        env += ((gActive ? 1.0f : 0.0f) - env) * envCoef;
        const bool reading = gActive || env > 0.0005f;

        if (reading && gMode == 3)
        {
            const float t = juce::jmin (1.0f, (float) gPhase / (float) gTotal);
            tapeRate = std::pow (1.0f - t, 1.5f);
            tapeGain = 1.0f - t * t;
        }

        // write the pitched signal into the glitch buffer first
        for (int c = 0; c < numCh; ++c)
            gbuf[c][(size_t) gW] = wetBuf.getReadPointer (c)[i];

        float monoSum = 0.0f;
        for (int c = 0; c < numCh; ++c)
        {
            float* w = io.getWritePointer (c);
            const float dryIn = w[i];

            // delayed dry
            auto& ring = dryRing[c];
            ring[(size_t) dryW] = dryIn;
            int r = dryW - latency;
            if (r < 0) r += dryRingSize;
            const float dry = ring[(size_t) r];

            const float clean = wetBuf.getReadPointer (c)[i];
            float wet = clean;
            if (reading)
            {
                const float g = crushSample (c, readGlitch (c));
                wet = clean + (g - clean) * env;
            }

            float res = softClip ((dry * (1.0f - mix) + wet * mix) * gain);
            w[i] = res;
            peak[c] = juce::jmax (peak[c], std::abs (res));
            monoSum += res;
        }

        if (++dryW >= dryRingSize) dryW = 0;

        if (reading)
        {
            ++gPhase;
            if (gMode == 3) gReadPos += (double) tapeRate;
        }
        if (gActive && --gRemain <= 0)
            gActive = false;

        if (++gW >= gLen) gW = 0;

        // scope (decimated)
        if (++scopeCounter >= 8)
        {
            scopeCounter = 0;
            scope[(size_t) scopeW].store (monoSum / (float) numCh, std::memory_order_relaxed);
            scopeW = (scopeW + 1) & (scopeSize - 1);
        }
    }

    scopeWrite.store (scopeW, std::memory_order_relaxed);
    outPeak[0].store (peak[0]);
    outPeak[1].store (numCh > 1 ? peak[1] : peak[0]);
}

//==============================================================================
juce::AudioProcessorEditor* VoidShiftProcessor::createEditor()
{
    return new VoidShiftEditor (*this);
}

void VoidShiftProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void VoidShiftProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VoidShiftProcessor();
}
