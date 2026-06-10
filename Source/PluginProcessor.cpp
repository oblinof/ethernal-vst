#include "PluginProcessor.h"
#include "PluginEditor.h"

// ─────────────────────────────────────────────────────────────────────────────
// Parameter layout
// ─────────────────────────────────────────────────────────────────────────────
juce::AudioProcessorValueTreeState::ParameterLayout EthernalProcessor::createParams()
{
    using FloatParam = juce::AudioParameterFloat;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    p.emplace_back (std::make_unique<FloatParam>("grainMs",    "Grain Size",     100.f, 3000.f, 1200.f));
    p.emplace_back (std::make_unique<FloatParam>("density",    "Density",          1.f,   30.f,   12.f));
    p.emplace_back (std::make_unique<FloatParam>("spread",     "Spread",           0.f,    1.f,   0.8f));
    p.emplace_back (std::make_unique<FloatParam>("tone",       "Tone",             0.f,    1.f,   0.8f));
    p.emplace_back (std::make_unique<FloatParam>("volume",     "Volume",           0.f,    1.f,   0.7f));
    p.emplace_back (std::make_unique<FloatParam>("reverbMix",  "Reverb",           0.f,  0.95f,   0.6f));
    p.emplace_back (std::make_unique<FloatParam>("delayTime",  "Delay Time",     0.01f,   2.0f,   0.5f));
    p.emplace_back (std::make_unique<FloatParam>("delayFb",    "Delay Feedback",   0.f,   0.9f,   0.4f));
    p.emplace_back (std::make_unique<FloatParam>("stereoMode", "Stereo Mode",      0.f,    2.f,    2.f));
    p.emplace_back (std::make_unique<FloatParam>("stereoW",    "Stereo Width",     0.f,    1.f,   0.8f));
    p.emplace_back (std::make_unique<FloatParam>("regStart",   "Region Start",     0.f,    1.f,    0.f));
    p.emplace_back (std::make_unique<FloatParam>("regEnd",     "Region End",       0.f,    1.f,    1.f));

    return { p.begin(), p.end() };
}

// ─────────────────────────────────────────────────────────────────────────────
// Constructor / Destructor
// ─────────────────────────────────────────────────────────────────────────────
EthernalProcessor::EthernalProcessor()
    : AudioProcessor (BusesProperties()
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
    , apvts (*this, nullptr, "PARAMS", createParams())
{
    const juce::StringArray ids {
        "grainMs","density","spread","tone","volume",
        "reverbMix","delayTime","delayFb","stereoMode","stereoW","regStart","regEnd"
    };
    for (auto& id : ids)
        apvts.addParameterListener (id, this);
}

EthernalProcessor::~EthernalProcessor()
{
    const juce::StringArray ids {
        "grainMs","density","spread","tone","volume",
        "reverbMix","delayTime","delayFb","stereoMode","stereoW","regStart","regEnd"
    };
    for (auto& id : ids)
        apvts.removeParameterListener (id, this);
}

// ─────────────────────────────────────────────────────────────────────────────
// Parameter changes (message thread → write to atomics)
// ─────────────────────────────────────────────────────────────────────────────
void EthernalProcessor::parameterChanged (const juce::String& id, float v)
{
    if      (id == "grainMs")    pGrainMs    = v;
    else if (id == "density")    pDensity    = v;
    else if (id == "spread")     pSpread     = v;
    else if (id == "tone")       pTone       = v;
    else if (id == "volume")     pVolume     = v;
    else if (id == "reverbMix")  pRevMix     = v;
    else if (id == "delayTime")  pDelayT     = v;
    else if (id == "delayFb")    pDelayFb    = v;
    else if (id == "stereoMode") pStereoMode = v;
    else if (id == "stereoW")    pStereoW    = v;
    else if (id == "regStart")   pRegStart   = v;
    else if (id == "regEnd")     pRegEnd     = v;
}

// ─────────────────────────────────────────────────────────────────────────────
// Bus layout
// ─────────────────────────────────────────────────────────────────────────────
bool EthernalProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

// ─────────────────────────────────────────────────────────────────────────────
// Prepare
// ─────────────────────────────────────────────────────────────────────────────
void EthernalProcessor::prepareToPlay (double sr, int /*blockSize*/)
{
    sampleRate_           = sr;
    nextGrainInSamples    = 0.0;
    totalSamplesPlayed    = 0.0;
    fluxState             = 0.0;

    for (auto& g : grains) g = Grain{};

    // Reverb
    reverb.reset();
    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = sr;
    spec.maximumBlockSize = 512;
    spec.numChannels      = 2;
    reverb.prepare (spec);

    // Delay line: 5 seconds stereo
    int delaySize = static_cast<int>(sr * 5.0) + 1;
    delayBuf.setSize (2, delaySize, false, true, false);
    delayWritePos = 0;
    dlpL = dlpR = 0.f;
}

// ─────────────────────────────────────────────────────────────────────────────
// File loading  (called from message thread or background thread)
// ─────────────────────────────────────────────────────────────────────────────
void EthernalProcessor::loadFile (const juce::File& file)
{
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (file));
    if (!reader) return;

    // Cap at 10 minutes to avoid massive allocations
    auto numSamples = juce::jmin (reader->lengthInSamples,
                                  static_cast<juce::int64> (sampleRate_ * 600.0));

    // Write into the inactive buffer slot
    const int wi = writeIdx.load (std::memory_order_relaxed);
    srcBufs[wi].setSize (static_cast<int>(reader->numChannels),
                         static_cast<int>(numSamples),
                         false, false, false);
    reader->read (&srcBufs[wi], 0, static_cast<int>(numSamples), 0, true, true);

    // Promote to active — audio thread will pick this up on the next block
    activeIdx.store (wi,     std::memory_order_release);
    writeIdx .store (1 - wi, std::memory_order_relaxed);
    fileLoaded.store (true,  std::memory_order_release);

    displayName = file.getFileNameWithoutExtension();
    filePath    = file.getFullPathName();

    // Build display peaks (downsampled for the waveform UI — message thread only)
    const int numPeaks = 512;
    displayPeaks.assign (numPeaks, 0.f);
    const int total   = static_cast<int>(numSamples);
    const float step  = static_cast<float>(total) / numPeaks;

    for (int i = 0; i < numPeaks; ++i)
    {
        const int s = static_cast<int>(i * step);
        const int e = static_cast<int>((i + 1) * step);
        float pk = 0.f;
        for (int ch = 0; ch < srcBufs[wi].getNumChannels(); ++ch)
        {
            const float* d = srcBufs[wi].getReadPointer (ch);
            for (int j = s; j < e && j < total; j += 4)   // stride 4 for speed
                pk = std::max (pk, std::abs (d[j]));
        }
        displayPeaks[i] = pk;
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// processBlock — audio thread
// ─────────────────────────────────────────────────────────────────────────────
void EthernalProcessor::processBlock (juce::AudioBuffer<float>& output,
                                       juce::MidiBuffer& /*midi*/)
{
    juce::ScopedNoDenormals noD;
    output.clear();

    if (!fileLoaded.load (std::memory_order_acquire)) return;

    // Snapshot active buffer index once per block
    const int ai  = activeIdx.load (std::memory_order_acquire);
    const juce::AudioBuffer<float>& src = srcBufs[ai];
    const int srcLen = src.getNumSamples();
    if (srcLen == 0) return;

    // ── Read parameter cache ───────────────────────────────────────────────
    const float grainMs   = pGrainMs  .load();
    const float density   = pDensity  .load();
    const float tone      = pTone     .load();
    const float volume    = pVolume   .load();
    const float regStart  = pRegStart .load();
    const float regEnd    = pRegEnd   .load();

    const int numOut = output.getNumSamples();

    // ── Pre-compute per-block constants ───────────────────────────────────
    // Lowpass coefficient from tone (matches original JS formula)
    const float fc      = 60.f * std::pow (250.f, tone);
    const float lpCoeff = 1.f - std::exp (
        -juce::MathConstants<float>::twoPi * fc / static_cast<float>(sampleRate_));

    // Density-based gain scaling (anti-clip)
    const float grainGain = 0.6f / std::sqrt (std::max (1.f, density));

    // Grain spawn interval in samples
    const double grainInterval = (static_cast<double>(grainMs) / 1000.0)
                                / static_cast<double>(std::max (1.f, density))
                                * sampleRate_;

    float* outL = output.getWritePointer (0);
    float* outR = output.getWritePointer (1);

    // ── Sample loop ───────────────────────────────────────────────────────
    for (int i = 0; i < numOut; ++i)
    {
        // Schedule a new grain?
        if (--nextGrainInSamples <= 0.0)
        {
            spawnGrain();
            nextGrainInSamples += grainInterval;
        }

        float sumL = 0.f, sumR = 0.f;

        // Process all active grains
        for (auto& g : grains)
        {
            if (!g.active) continue;

            const int sp = g.srcStart + g.cur;
            if (sp >= srcLen) { g.active = false; continue; }

            // Read source sample (mono or stereo)
            const float sL = src.getSample (0, sp);
            const float sR = src.getNumChannels() > 1 ? src.getSample (1, sp) : sL;

            // Lowpass filter (one-pole per channel)
            g.lpL += lpCoeff * (sL - g.lpL);
            g.lpR += lpCoeff * (sR - g.lpR);

            // Hanning window × density gain
            const float win = g.window() * grainGain;

            // Equal-power panning
            const float panL = std::sqrt (0.5f * (1.f - g.pan));
            const float panR = std::sqrt (0.5f * (1.f + g.pan));
            sumL += g.lpL * win * panL;
            sumR += g.lpR * win * panR;

            if (++g.cur >= g.lengthSamples) g.active = false;
        }

        outL[i] = sumL * volume;
        outR[i] = sumR * volume;
        totalSamplesPlayed += 1.0;
    }

    // ── Delay effect ─────────────────────────────────────────────────────
    {
        const float delayT  = pDelayT .load();
        const float delayFb = pDelayFb.load();
        const int   dBufSz  = delayBuf.getNumSamples();
        const int   delayS  = juce::jlimit (1, dBufSz - 1,
                                static_cast<int>(delayT * sampleRate_));
        // Tape-style LP coefficient (~1 kHz at 48 kHz)
        const float dlpC    = 1.f - std::exp (
            -juce::MathConstants<float>::twoPi * 1000.f / static_cast<float>(sampleRate_));

        float* dL = delayBuf.getWritePointer (0);
        float* dR = delayBuf.getWritePointer (1);

        for (int i = 0; i < numOut; ++i)
        {
            const int readPos = (delayWritePos - delayS + dBufSz) % dBufSz;

            // One-pole LP on the feedback
            dlpL += dlpC * (dL[readPos] - dlpL);
            dlpR += dlpC * (dR[readPos] - dlpR);

            // Write input + filtered feedback to delay buffer
            dL[delayWritePos] = outL[i] + dlpL * delayFb;
            dR[delayWritePos] = outR[i] + dlpR * delayFb;

            // Mix delayed signal into output
            outL[i] += dlpL * 0.5f;
            outR[i] += dlpR * 0.5f;

            delayWritePos = (delayWritePos + 1) % dBufSz;
        }
    }

    // ── Reverb ────────────────────────────────────────────────────────────
    {
        const float mix = pRevMix.load();
        juce::dsp::Reverb::Parameters rp;
        rp.roomSize   = 0.82f;
        rp.damping    = 0.5f;
        rp.wetLevel   = mix * 0.98f;
        rp.dryLevel   = 1.f - mix * 0.5f;
        rp.width      = 1.f;
        rp.freezeMode = 0.f;
        reverb.setParameters (rp);

        juce::dsp::AudioBlock<float>              block (output);
        juce::dsp::ProcessContextReplacing<float> ctx   (block);
        reverb.process (ctx);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// spawnGrain — audio thread
// ─────────────────────────────────────────────────────────────────────────────
void EthernalProcessor::spawnGrain()
{
    // Find a free grain slot
    Grain* g = nullptr;
    for (auto& gr : grains)
        if (!gr.active) { g = &gr; break; }
    if (!g) return;   // polyphony limit reached

    const int ai     = activeIdx.load (std::memory_order_relaxed);
    const int srcLen = srcBufs[ai].getNumSamples();
    if (srcLen == 0) return;

    const float rs    = pRegStart.load();
    const float re    = pRegEnd.load();
    const float sp    = pSpread.load();
    const float gMs   = pGrainMs.load();
    const int   mode  = static_cast<int>(std::round (pStereoMode.load()));
    const float w     = pStereoW.load();

    // Source position within selected region
    const float startS   = rs * static_cast<float>(srcLen);
    const float endS     = re * static_cast<float>(srcLen);
    const float regionW  = endS - startS;
    const float mid      = startS + regionW * 0.5f;
    const float range    = regionW * sp;
    float offset         = mid + (rand01 (rng) * range - range * 0.5f);

    int grainLen = static_cast<int>(gMs / 1000.f * static_cast<float>(sampleRate_));
    grainLen     = std::max (1, grainLen);
    offset       = juce::jlimit (0.f, static_cast<float>(srcLen - grainLen - 1), offset);

    g->srcStart      = static_cast<int>(offset);
    g->lengthSamples = grainLen;
    g->cur           = 0;
    g->lpL = g->lpR  = 0.f;
    g->pan           = nextPan (mode, w);
    g->active        = true;
}

// ─────────────────────────────────────────────────────────────────────────────
// nextPan — stereo positioning modes
// ─────────────────────────────────────────────────────────────────────────────
float EthernalProcessor::nextPan (int mode, float w)
{
    float pan = 0.f;
    switch (mode)
    {
        case 0: // CLOUD — random scatter
            pan = (rand01 (rng) * 2.f - 1.f) * w;
            break;

        case 1: // TIDES — slow sinusoidal sweep (matches JS: sin(time * 0.3))
        {
            float t = static_cast<float>(totalSamplesPlayed / sampleRate_);
            pan = std::sin (t * 0.3f) * w;
            break;
        }

        default: // FLUX — random walk (same algorithm as original)
            fluxState += static_cast<double>(rand01 (rng) * 0.5f - 0.25f);
            fluxState  = juce::jlimit (-1.2, 1.2, fluxState);
            pan = static_cast<float>(fluxState) * w;
            break;
    }
    return juce::jlimit (-1.f, 1.f, pan);
}

// ─────────────────────────────────────────────────────────────────────────────
// State save / restore
// ─────────────────────────────────────────────────────────────────────────────
void EthernalProcessor::getStateInformation (juce::MemoryBlock& data)
{
    auto state = apvts.copyState();
    state.setProperty ("filePath", filePath, nullptr);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, data);
}

void EthernalProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, size));
    if (!xml) return;
    auto state = juce::ValueTree::fromXml (*xml);
    apvts.replaceState (state);

    // Reload the sample if the project references a file path
    juce::String fp = state["filePath"].toString();
    if (fp.isNotEmpty())
    {
        juce::File f (fp);
        if (f.existsAsFile())
            loadFile (f);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Factory
// ─────────────────────────────────────────────────────────────────────────────
juce::AudioProcessorEditor* EthernalProcessor::createEditor()
{
    return new EthernalEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EthernalProcessor();
}
