#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// ─────────────────────────────────────────────────────────────────────────────
// Dark look-and-feel: black bg, green arc knobs, mono labels
// ─────────────────────────────────────────────────────────────────────────────
class EthernalLAF : public juce::LookAndFeel_V4
{
public:
    EthernalLAF();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h,
                           float sliderPos, float startAngle, float endAngle,
                           juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&,
                                const juce::Colour& backgroundColour,
                                bool shouldDrawButtonAsHighlighted,
                                bool shouldDrawButtonAsDown) override;

    juce::Font getLabelFont (juce::Label&) override;
};

// ─────────────────────────────────────────────────────────────────────────────
// Waveform display — paints peaks + draggable region handles
// ─────────────────────────────────────────────────────────────────────────────
class WaveformComponent : public juce::Component
{
public:
    explicit WaveformComponent (EthernalProcessor& p);

    void paint        (juce::Graphics&) override;
    void mouseDown    (const juce::MouseEvent&) override;
    void mouseDrag    (const juce::MouseEvent&) override;
    void mouseUp      (const juce::MouseEvent&) override;
    void mouseMove    (const juce::MouseEvent&) override;

private:
    EthernalProcessor& proc;

    enum class Drag { None, Left, Right, Move };
    Drag  dragMode         = Drag::None;
    float dragOriginX      = 0.f;
    float dragOriginStart  = 0.f;
    float dragOriginEnd    = 1.f;

    float getRS() const;
    float getRE() const;
    void  setRS (float v);
    void  setRE (float v);
    bool  nearHandle (float mx, float hx) const;
};

// ─────────────────────────────────────────────────────────────────────────────
// Main editor
// ─────────────────────────────────────────────────────────────────────────────
class EthernalEditor : public juce::AudioProcessorEditor
                     , public juce::FileDragAndDropTarget
                     , private juce::Timer
{
public:
    explicit EthernalEditor (EthernalProcessor&);
    ~EthernalEditor() override;

    void paint   (juce::Graphics&) override;
    void resized ()                override;

    // FileDragAndDropTarget
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    // Timer — refresh waveform + mode button text
    void timerCallback() override;

    void openFileChooser();
    void cycleStereoMode();

    EthernalProcessor& proc;
    EthernalLAF        laf;

    // ── Header ───────────────────────────────────────────────────────────────
    juce::TextButton loadBtn  { "LOAD" };
    juce::Label      fileLabel;

    // ── Waveform ─────────────────────────────────────────────────────────────
    WaveformComponent waveform;

    // ── Knobs (9 total) ───────────────────────────────────────────────────────
    juce::Slider sGrain, sDens, sSpread, sTone, sVol;
    juce::Slider sRev,   sDlyT, sDlyFb,  sWid;

    // ── Labels ────────────────────────────────────────────────────────────────
    juce::Label lGrain  {"","GRAIN"},   lDens  {"","DENSITY"}, lSpread {"","SPREAD"};
    juce::Label lTone   {"","TONE"},    lVol   {"","VOLUME"};
    juce::Label lRev    {"","REVERB"},  lDlyT  {"","DELAY"},   lDlyFb  {"","FEEDBK"};
    juce::Label lWid    {"","WIDTH"};

    // ── Stereo-mode button ────────────────────────────────────────────────────
    juce::TextButton modeBtn { "FLUX" };

    // ── APVTS slider attachments ──────────────────────────────────────────────
    using Att = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Att> aGrain, aDens, aSpread, aTone, aVol;
    std::unique_ptr<Att> aRev, aDlyT, aDlyFb, aWid;

    // ── Footer label ──────────────────────────────────────────────────────────
    juce::Label footer;

    bool prevLoaded = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EthernalEditor)
};
