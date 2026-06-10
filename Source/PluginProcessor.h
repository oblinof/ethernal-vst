#pragma once
#include <JuceHeader.h>
#include <array>
#include <random>
#include <atomic>
#include <cmath>

// ─────────────────────────────────────────────────────────────────────────────
// A single grain: tiny playback window from the source buffer
// ─────────────────────────────────────────────────────────────────────────────
struct Grain
{
    bool  active        = false;
    int   srcStart      = 0;   // start sample in source buffer
    int   lengthSamples = 0;   // total duration in samples
    int   cur           = 0;   // current sample within grain
    float pan           = 0.f; // stereo position -1..1
    float lpL           = 0.f; // one-pole lowpass state (L, R)
    float lpR           = 0.f;

    // Hanning window — smoothly fades in and out
    float window() const noexcept
    {
        if (lengthSamples <= 0) return 0.f;
        float t = static_cast<float>(cur) / static_cast<float>(lengthSamples);
        return 0.5f * (1.f - std::cos(juce::MathConstants<float>::twoPi * t));
    }
};

// ─────────────────────────────────────────────────────────────────────────────
// Main audio processor
// ─────────────────────────────────────────────────────────────────────────────
class EthernalProcessor final
    : public juce::AudioProcessor
    , public juce::AudioProcessorValueTreeState::Listener
{
public:
    EthernalProcessor();
    ~EthernalProcessor() override;

    // ── AudioProcessor interface ──────────────────────────────────────────────
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Ethernal"; }
    bool   acceptsMidi()  const override { return false; }
    bool   producesMidi() const override { return false; }
    bool   isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int  getNumPrograms() override                          { return 1; }
    int  getCurrentProgram() override                       { return 0; }
    void setCurrentProgram (int) override                   {}
    const juce::String getProgramName (int) override        { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ── Parameter listener ────────────────────────────────────────────────────
    void parameterChanged (const juce::String& paramID, float newValue) override;

    // ── File loading (call from message thread) ───────────────────────────────
    void loadFile (const juce::File& file);
    bool hasFile()       const { return fileLoaded.load(); }
    juce::String getFileName() const { return displayName; }

    // ── Waveform data for the editor (message thread only) ───────────────────
    const std::vector<float>& getPeaks() const { return displayPeaks; }

    // ── Public APVTS ──────────────────────────────────────────────────────────
    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParams();

    // ── Lock-free double-buffer for source audio ──────────────────────────────
    // activeIdx and writeIdx are always different (0 and 1 or 1 and 0).
    // Message thread writes to srcBufs[writeIdx], then atomically promotes it
    // to activeIdx. Audio thread always reads from srcBufs[activeIdx].
    std::array<juce::AudioBuffer<float>, 2> srcBufs;
    std::atomic<int>  activeIdx { 0 };
    std::atomic<int>  writeIdx  { 1 };
    std::atomic<bool> fileLoaded { false };

    juce::String displayName;
    juce::String filePath;

    // ── Display peaks (message thread only — no lock needed) ─────────────────
    std::vector<float> displayPeaks;

    // ── Grain pool ────────────────────────────────────────────────────────────
    static constexpr int MAX_GRAINS = 64;
    Grain grains[MAX_GRAINS];

    // ── Scheduling state ──────────────────────────────────────────────────────
    double nextGrainInSamples  = 0.0;
    double totalSamplesPlayed  = 0.0;  // for tides mode LFO
    double fluxState           = 0.0;  // for flux mode random walk
    double sampleRate_         = 48000.0;

    // ── Random number generation ──────────────────────────────────────────────
    std::mt19937 rng { std::random_device{}() };
    std::uniform_real_distribution<float> rand01 { 0.f, 1.f };

    // ── Effects ───────────────────────────────────────────────────────────────
    juce::dsp::Reverb reverb;

    juce::AudioBuffer<float> delayBuf;      // stereo circular delay line
    int   delayWritePos = 0;
    float dlpL = 0.f, dlpR = 0.f;          // tape-style lowpass state

    // ── Atomic parameter cache ────────────────────────────────────────────────
    // parameterChanged() (message thread) writes; processBlock() (audio thread) reads.
    std::atomic<float> pGrainMs  { 1200.f };
    std::atomic<float> pDensity  {   12.f };
    std::atomic<float> pSpread   {   0.8f };
    std::atomic<float> pTone     {   0.8f };
    std::atomic<float> pVolume   {   0.7f };
    std::atomic<float> pRevMix   {   0.6f };
    std::atomic<float> pDelayT   {   0.5f };
    std::atomic<float> pDelayFb  {   0.4f };
    std::atomic<float> pStereoMode {  2.f };  // 0=cloud 1=tides 2=flux
    std::atomic<float> pStereoW  {   0.8f };
    std::atomic<float> pRegStart {   0.f  };
    std::atomic<float> pRegEnd   {   1.f  };

    // ── Internal helpers ──────────────────────────────────────────────────────
    void  spawnGrain();
    float nextPan (int mode, float width);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EthernalProcessor)
};
