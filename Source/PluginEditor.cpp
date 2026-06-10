#include "PluginEditor.h"
#include "PluginProcessor.h"

// ═════════════════════════════════════════════════════════════════════════════
//  Colours
// ═════════════════════════════════════════════════════════════════════════════
static const juce::Colour kBg     { 0xff000000 };
static const juce::Colour kPanel  { 0xff0a0a0a };
static const juce::Colour kBorder { 0xff1c1c1c };
static const juce::Colour kGreen  { 0xff22c55e };
static const juce::Colour kDim    { 0xff444444 };
static const juce::Colour kMuted  { 0xff2a2a2a };
static const juce::Colour kText   { 0xffaaaaaa };
static const juce::Colour kWhite  { 0xffffffff };

// ═════════════════════════════════════════════════════════════════════════════
//  EthernalLAF
// ═════════════════════════════════════════════════════════════════════════════
EthernalLAF::EthernalLAF()
{
    setColour (juce::Slider::rotarySliderFillColourId,     kGreen);
    setColour (juce::Slider::rotarySliderOutlineColourId,  kMuted);
    setColour (juce::Slider::thumbColourId,                kGreen);
    setColour (juce::Slider::textBoxTextColourId,          kDim);
    setColour (juce::Slider::textBoxBackgroundColourId,    juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId,       juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId,     kGreen.withAlpha (0.3f));
    setColour (juce::Label::textColourId,                  kText);
    setColour (juce::TextButton::buttonColourId,           kPanel);
    setColour (juce::TextButton::buttonOnColourId,         kMuted);
    setColour (juce::TextButton::textColourOffId,          kDim);
    setColour (juce::TextButton::textColourOnId,           kGreen);
    setColour (juce::ComboBox::outlineColourId,            kBorder);
}

void EthernalLAF::drawRotarySlider (juce::Graphics& g,
                                     int x, int y, int width, int height,
                                     float sliderPos,
                                     float startAngle, float endAngle,
                                     juce::Slider& /*slider*/)
{
    auto b  = juce::Rectangle<float> ((float)x, (float)y, (float)width, (float)height).reduced (5.f);
    float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    float cx = b.getCentreX(), cy = b.getCentreY();
    float trackW = 3.5f;

    // Background ring
    {
        juce::Path p;
        p.addCentredArc (cx, cy, r - trackW * 0.5f, r - trackW * 0.5f,
                         0.f, startAngle, endAngle, true);
        g.setColour (kMuted);
        g.strokePath (p, juce::PathStrokeType (trackW,
            juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Value arc
    if (sliderPos > 0.f)
    {
        juce::Path p;
        float angle = startAngle + sliderPos * (endAngle - startAngle);
        p.addCentredArc (cx, cy, r - trackW * 0.5f, r - trackW * 0.5f,
                         0.f, startAngle, angle, true);
        g.setColour (kGreen);
        g.strokePath (p, juce::PathStrokeType (trackW,
            juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Inner fill
    g.setColour (juce::Colour (0xff0d0d0d));
    g.fillEllipse (cx - r * 0.62f, cy - r * 0.62f, r * 1.24f, r * 1.24f);

    // Indicator dot
    {
        float angle  = startAngle + sliderPos * (endAngle - startAngle);
        float dotR   = r * 0.45f;
        float dx     = cx + dotR * std::sin (angle);
        float dy     = cy - dotR * std::cos (angle);
        g.setColour (kGreen);
        g.fillEllipse (dx - 2.5f, dy - 2.5f, 5.f, 5.f);
    }
}

void EthernalLAF::drawButtonBackground (juce::Graphics& g, juce::Button& btn,
                                          const juce::Colour& /*bg*/,
                                          bool highlighted, bool down)
{
    auto b = btn.getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (down ? kMuted : (highlighted ? juce::Colour (0xff1a1a1a) : kPanel));
    g.fillRoundedRectangle (b, 3.f);
    g.setColour (btn.getToggleState() ? kGreen.withAlpha (0.6f) : kBorder);
    g.drawRoundedRectangle (b, 3.f, 1.f);
}

juce::Font EthernalLAF::getLabelFont (juce::Label&)
{
    return juce::Font (juce::Font::getDefaultMonospacedFontName(), 9.f, juce::Font::plain);
}

// ═════════════════════════════════════════════════════════════════════════════
//  WaveformComponent
// ═════════════════════════════════════════════════════════════════════════════
WaveformComponent::WaveformComponent (EthernalProcessor& p) : proc (p)
{
    setMouseCursor (juce::MouseCursor::CrosshairCursor);
}

float WaveformComponent::getRS() const
{
    auto* param = proc.apvts.getParameter ("regStart");
    return param ? param->getValue() : 0.f;
}
float WaveformComponent::getRE() const
{
    auto* param = proc.apvts.getParameter ("regEnd");
    return param ? param->getValue() : 1.f;
}
void WaveformComponent::setRS (float v)
{
    if (auto* p = proc.apvts.getParameter ("regStart"))
        p->setValueNotifyingHost (juce::jlimit (0.f, 0.98f, v));
}
void WaveformComponent::setRE (float v)
{
    if (auto* p = proc.apvts.getParameter ("regEnd"))
        p->setValueNotifyingHost (juce::jlimit (0.02f, 1.f, v));
}
bool WaveformComponent::nearHandle (float mx, float hx) const
{
    return std::abs (mx - hx) < (16.f / (float) getWidth());
}

// ─── paint ───────────────────────────────────────────────────────────────────
void WaveformComponent::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.fillAll (kPanel);
    g.setColour (kBorder);
    g.drawRect (b, 1.f);

    const auto& peaks = proc.getPeaks();
    if (peaks.empty())
    {
        g.setColour (kDim);
        g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 11.f, juce::Font::plain));
        g.drawText ("DRAG AN AUDIO FILE HERE", b, juce::Justification::centred);
        return;
    }

    const float rs    = getRS();
    const float re    = getRE();
    const float W     = b.getWidth();
    const float H     = b.getHeight();
    const float cy    = H * 0.5f;
    const float halfH = H * 0.38f;
    const int   np    = (int) peaks.size();
    const float bw    = W / np;

    // Inactive waveform (dim)
    g.setColour (kMuted);
    for (int i = 0; i < np; ++i)
    {
        float h = peaks[i] * halfH * 2.f;
        g.fillRect (i * bw, cy - h * 0.5f, std::max (1.f, bw - 0.5f), h);
    }

    // Active region clip
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion ({ (int)(rs * W), 0,
                              (int)((re - rs) * W), (int) H });

        // Green waveform inside region
        g.setColour (kGreen);
        for (int i = 0; i < np; ++i)
        {
            float h = peaks[i] * halfH * 2.f;
            g.fillRect (i * bw, cy - h * 0.5f, std::max (1.f, bw - 0.5f), h);
        }

        // Tinted overlay
        g.setColour (kGreen.withAlpha (0.06f));
        g.fillRect (b);
    }

    // Handles
    float lx = rs * W, rx = re * W;
    g.setColour (kWhite.withAlpha (0.85f));
    g.fillRect (lx - 1.5f, 0.f, 3.f, H);
    g.fillRect (rx - 1.5f, 0.f, 3.f, H);

    // Triangle grips
    auto drawGrip = [&] (float px, bool pointRight)
    {
        juce::Path tri;
        float sz = 7.f;
        if (pointRight) {
            tri.addTriangle (px, 0.f, px, sz * 2.f, px + sz, sz);
        } else {
            tri.addTriangle (px, 0.f, px, sz * 2.f, px - sz, sz);
        }
        g.setColour (kGreen);
        g.fillPath (tri);
    };
    drawGrip (lx, true);
    drawGrip (rx, false);

    // Hint text
    g.setColour (kDim);
    g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 8.f, juce::Font::plain));
    g.drawText ("DRAG HANDLES  |  DRAG REGION", b.reduced (6, 2),
                juce::Justification::bottomRight);
}

// ─── mouse ───────────────────────────────────────────────────────────────────
void WaveformComponent::mouseDown (const juce::MouseEvent& e)
{
    if (proc.getPeaks().empty()) return;

    float mx = juce::jlimit (0.f, 1.f, (float) e.x / (float) getWidth());
    float rs = getRS(), re = getRE();
    dragOriginX     = mx;
    dragOriginStart = rs;
    dragOriginEnd   = re;

    if      (nearHandle (mx, rs)) dragMode = Drag::Left;
    else if (nearHandle (mx, re)) dragMode = Drag::Right;
    else if (mx > rs && mx < re)  dragMode = Drag::Move;
    else
    {
        // Click outside: re-centre region at click point
        float w = re - rs;
        float ns = juce::jlimit (0.f, 1.f - w, mx - w * 0.5f);
        setRS (ns);
        setRE (ns + w);
        dragMode        = Drag::Move;
        dragOriginStart = ns;
        dragOriginEnd   = ns + w;
    }
}

void WaveformComponent::mouseDrag (const juce::MouseEvent& e)
{
    if (dragMode == Drag::None || proc.getPeaks().empty()) return;

    float mx    = juce::jlimit (0.f, 1.f, (float) e.x / (float) getWidth());
    float delta = mx - dragOriginX;

    switch (dragMode)
    {
        case Drag::Left:
            setRS (juce::jlimit (0.f, dragOriginEnd - 0.01f, mx));
            break;

        case Drag::Right:
            setRE (juce::jlimit (dragOriginStart + 0.01f, 1.f, mx));
            break;

        case Drag::Move:
        {
            float w    = dragOriginEnd - dragOriginStart;
            float newS = juce::jlimit (0.f, 1.f - w, dragOriginStart + delta);
            setRS (newS);
            setRE (newS + w);
            break;
        }
        default: break;
    }
    repaint();
}

void WaveformComponent::mouseUp (const juce::MouseEvent&)
{
    dragMode = Drag::None;
}

void WaveformComponent::mouseMove (const juce::MouseEvent& e)
{
    if (proc.getPeaks().empty()) return;
    float mx = (float) e.x / (float) getWidth();
    float rs = getRS(), re = getRE();

    if (nearHandle (mx, rs) || nearHandle (mx, re))
        setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
    else if (mx > rs && mx < re)
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    else
        setMouseCursor (juce::MouseCursor::CrosshairCursor);
}

// ═════════════════════════════════════════════════════════════════════════════
//  EthernalEditor
// ═════════════════════════════════════════════════════════════════════════════
EthernalEditor::EthernalEditor (EthernalProcessor& p)
    : AudioProcessorEditor (&p), proc (p), waveform (p)
{
    setLookAndFeel (&laf);
    setSize (860, 550);
    setResizable (false, false);

    // ── Header ────────────────────────────────────────────────────────────────
    addAndMakeVisible (loadBtn);
    loadBtn.setButtonText ("LOAD FILE");
    loadBtn.onClick = [this] { openFileChooser(); };

    fileLabel.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 11.f, juce::Font::plain));
    fileLabel.setColour (juce::Label::textColourId, kText);
    fileLabel.setText ("DROP AUDIO FILE  OR  CLICK LOAD", juce::dontSendNotification);
    addAndMakeVisible (fileLabel);

    // ── Waveform ──────────────────────────────────────────────────────────────
    addAndMakeVisible (waveform);

    // ── Helper to wire up a knob + label ─────────────────────────────────────
    auto wire = [&] (juce::Slider& s, juce::Label& l,
                     const juce::String& pid, std::unique_ptr<Att>& att)
    {
        s.setSliderStyle (juce::Slider::Rotary);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 14);

        // Smooth drag behaviour — no snapping, fine control with shift
        s.setSliderSnapsToMousePosition (false);
        s.setScrollWheelEnabled (true);
        s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                               juce::MathConstants<float>::pi * 2.75f, true);

        addAndMakeVisible (s);

        l.setJustificationType (juce::Justification::centred);
        l.setColour (juce::Label::textColourId, kDim);
        addAndMakeVisible (l);

        att = std::make_unique<Att> (proc.apvts, pid, s);
    };

    wire (sGrain,  lGrain,  "grainMs",   aGrain);
    wire (sDens,   lDens,   "density",   aDens);
    wire (sSpread, lSpread, "spread",    aSpread);
    wire (sTone,   lTone,   "tone",      aTone);
    wire (sVol,    lVol,    "volume",    aVol);
    wire (sRev,    lRev,    "reverbMix", aRev);
    wire (sDlyT,   lDlyT,   "delayTime", aDlyT);
    wire (sDlyFb,  lDlyFb,  "delayFb",  aDlyFb);
    wire (sWid,    lWid,    "stereoW",  aWid);

    // ── Mode button ───────────────────────────────────────────────────────────
    addAndMakeVisible (modeBtn);
    modeBtn.setButtonText ("FLUX");
    modeBtn.setColour (juce::TextButton::textColourOffId, kGreen);
    modeBtn.onClick = [this] { cycleStereoMode(); };

    // ── Footer ────────────────────────────────────────────────────────────────
    footer.setText ("ETHERNAL GRANULAR  //  VST3  //  v1.0",
                    juce::dontSendNotification);
    footer.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 8.f, juce::Font::plain));
    footer.setColour (juce::Label::textColourId, kBorder.brighter (0.4f));
    footer.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (footer);

    startTimerHz (20);
}

EthernalEditor::~EthernalEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

// ─── timerCallback ───────────────────────────────────────────────────────────
void EthernalEditor::timerCallback()
{
    bool loaded = proc.hasFile();
    if (loaded != prevLoaded)
    {
        prevLoaded = loaded;
        fileLabel.setText (loaded ? proc.getFileName()
                                  : "DROP AUDIO FILE  OR  CLICK LOAD",
                           juce::dontSendNotification);
    }

    // Sync mode button label
    auto* mp = proc.apvts.getParameter ("stereoMode");
    if (mp)
    {
        int m = static_cast<int>(std::round (mp->getValue() * 2.f));
        const char* names[] = { "CLOUD", "TIDES", "FLUX" };
        modeBtn.setButtonText (names[juce::jlimit (0, 2, m)]);
    }

    waveform.repaint();
}

// ─── openFileChooser ─────────────────────────────────────────────────────────
void EthernalEditor::openFileChooser()
{
    auto chooser = std::make_shared<juce::FileChooser> (
        "Open Audio File", juce::File{},
        "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");

    chooser->launchAsync (
        juce::FileBrowserComponent::openMode |
        juce::FileBrowserComponent::canSelectFiles,
        [this, chooser] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (f.existsAsFile())
                proc.loadFile (f);
        });
}

// ─── cycleStereoMode ─────────────────────────────────────────────────────────
void EthernalEditor::cycleStereoMode()
{
    auto* p = proc.apvts.getParameter ("stereoMode");
    if (!p) return;
    int cur  = static_cast<int>(std::round (p->getValue() * 2.f));
    int next = (cur + 1) % 3;
    p->setValueNotifyingHost (static_cast<float>(next) / 2.f);
}

// ─── File drag & drop ────────────────────────────────────────────────────────
bool EthernalEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
    {
        auto ext = juce::File (f).getFileExtension().toLowerCase();
        if (ext == ".wav"  || ext == ".aif"  || ext == ".aiff" ||
            ext == ".flac" || ext == ".ogg"  || ext == ".mp3")
            return true;
    }
    return false;
}

void EthernalEditor::filesDropped (const juce::StringArray& files, int, int)
{
    if (!files.isEmpty())
        proc.loadFile (juce::File (files[0]));
}

// ─── paint ───────────────────────────────────────────────────────────────────
void EthernalEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBg);

    const int W = getWidth();

    // Top bar background
    g.setColour (kPanel);
    g.fillRect (0, 0, W, 58);

    // Separator lines
    g.setColour (kBorder);
    g.drawHorizontalLine (58,  0.f, (float)W);
    g.drawHorizontalLine (220, 0.f, (float)W);
    g.drawHorizontalLine (310, 0.f, (float)W);
    g.drawHorizontalLine (430, 0.f, (float)W);

    // Title
    g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 26.f, juce::Font::bold));
    g.setColour (kWhite);
    g.drawText ("ETHERNAL", 20, 12, 200, 34, juce::Justification::left);

    // Version tag
    g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 8.f, juce::Font::plain));
    g.setColour (kDim);
    g.drawText ("GRANULAR SYNTH", 178, 22, 120, 14, juce::Justification::left);

    // Author tag
    g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 8.f, juce::Font::plain));
    g.setColour (kBorder.brighter (0.6f));
    g.drawText ("by oblinof", 178, 35, 120, 12, juce::Justification::left);

    // Section labels
    auto sectionLabel = [&] (const char* txt, int y) {
        g.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 8.f, juce::Font::plain));
        g.setColour (kBorder.brighter (0.5f));
        g.drawText (txt, 20, y, 200, 12, juce::Justification::left);
    };
    sectionLabel ("SOURCE REGION", 223);
    sectionLabel ("GRAIN ENGINE",  313);
    sectionLabel ("FX + STEREO",   433);
}

// ─── resized ─────────────────────────────────────────────────────────────────
void EthernalEditor::resized()
{
    const int W = getWidth(), H = getHeight();

    // Header row
    loadBtn  .setBounds (W - 110, 13, 90, 32);
    fileLabel.setBounds (310, 13, W - 440, 32);

    // Waveform
    waveform.setBounds (20, 64, W - 40, 148);

    // ── Row layout helper ─────────────────────────────────────────────────────
    const int KNOB_W  = 76;
    const int KNOB_H  = 76;
    const int LABEL_H = 13;
    const int COLS    = 5;
    const int marginX = 20;
    const int innerW  = W - marginX * 2;
    const int colW    = innerW / COLS;

    auto placeKnob = [&] (juce::Slider& s, juce::Label& l, int col, int rowY)
    {
        int cx = marginX + col * colW + colW / 2;
        s.setBounds (cx - KNOB_W / 2, rowY, KNOB_W, KNOB_H);
        l.setBounds (cx - 36, rowY + KNOB_H + 2, 72, LABEL_H);
    };

    // Row 1 — grain engine
    const int R1 = 325;
    placeKnob (sGrain,  lGrain,  0, R1);
    placeKnob (sDens,   lDens,   1, R1);
    placeKnob (sSpread, lSpread, 2, R1);
    placeKnob (sTone,   lTone,   3, R1);
    placeKnob (sVol,    lVol,    4, R1);

    // Row 2 — FX + stereo
    const int R2 = 445;
    placeKnob (sRev,   lRev,   0, R2);
    placeKnob (sDlyT,  lDlyT,  1, R2);
    placeKnob (sDlyFb, lDlyFb, 2, R2);
    placeKnob (sWid,   lWid,   3, R2);

    // Mode button — 5th column, row 2
    {
        int cx = marginX + 4 * colW + colW / 2;
        modeBtn.setBounds (cx - 36, R2 + 18, 72, 40);
    }

    // Footer
    footer.setBounds (20, H - 20, W - 40, 14);
}
