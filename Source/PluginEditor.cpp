#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
// COSTANTI GLOBALI PER FACILE MODIFICA
namespace UIConstants
{
    const int FFT_HEIGHT = 100;
    const int PRESET_HEIGHT = 35;
    const int TITLE_HEIGHT = 55;
    const int KNOB_SIZE = 70;
    const int KNOB_SPACING = 5;
    const int PLATE_WIDTH = 44;
    const int PLATE_HEIGHT = 14;
    const int BAND_TOP_SPACING = 35;
}

//==============================================================================
// FUNZIONI HELPER
static void drawScrew(juce::Graphics& g, float x, float y)
{
    float radius = 4.0f;

    g.setColour(juce::Colours::black.withAlpha(0.5f));
    g.fillEllipse(x - radius + 1, y - radius + 1, radius * 2, radius * 2);

    juce::ColourGradient screwGradient(
        juce::Colour(0xff5a5a5a), x - radius * 0.5f, y - radius * 0.5f,
        juce::Colour(0xff2a2a2a), x + radius * 0.5f, y + radius * 0.5f, true);
    g.setGradientFill(screwGradient);
    g.fillEllipse(x - radius, y - radius, radius * 2, radius * 2);

    g.setColour(juce::Colour(0xff1a1a1a));
    g.drawEllipse(x - radius, y - radius, radius * 2, radius * 2, 1.0f);
    g.drawLine(x - radius * 0.6f, y, x + radius * 0.6f, y, 1.5f);
    g.drawLine(x, y - radius * 0.6f, x, y + radius * 0.6f, 1.5f);

    g.setColour(juce::Colours::white.withAlpha(0.2f));
    g.fillEllipse(x - radius * 0.5f, y - radius * 0.7f, radius, radius * 0.6f);
}

static void drawParameterPlate(juce::Graphics& g, juce::Rectangle<int> area, const juce::String& text)
{
    g.setColour(juce::Colours::black.withAlpha(0.5f));
    g.fillRoundedRectangle(area.toFloat().translated(1, 1), 2.0f);

    juce::ColourGradient paramGradient(
        juce::Colour(0xff5a5a5a), area.getX(), area.getY(),
        juce::Colour(0xff3a3a3a), area.getX(), area.getBottom(), false);
    g.setGradientFill(paramGradient);
    g.fillRoundedRectangle(area.toFloat(), 2.0f);

    g.setColour(juce::Colour(0xff2a2a2a));
    g.drawRoundedRectangle(area.toFloat(), 2.0f, 0.8f);

    g.setColour(juce::Colours::white.withAlpha(0.15f));
    g.drawLine(area.getX() + 2, area.getY() + 1, area.getRight() - 2, area.getY() + 1, 0.5f);

    g.setColour(juce::Colours::black.withAlpha(0.7f));
    g.setFont(juce::Font("Arial", 8.0f, juce::Font::bold));
    g.drawText(text, area.translated(0, 0.5f), juce::Justification::centred);

    g.setColour(juce::Colour(0xffe0e0e0));
    g.drawText(text, area, juce::Justification::centred);
}

static void drawWoodTexture(juce::Graphics& g, juce::Rectangle<int> bounds)
{
    juce::Colour woodBase(0xff2d1b0e);
    juce::Colour woodDark(0xff1a0f08);
    juce::Colour woodLight(0xff4a2f1a);

    g.fillAll(woodBase);

    juce::Random random(12345);
    for (int x = 0; x < bounds.getWidth(); x += 3)
    {
        float variation = random.nextFloat() * 0.3f;
        g.setColour(woodBase.interpolatedWith(woodDark, variation));
        g.drawLine(x, 0, x, bounds.getHeight(), 3.0f);
    }

    for (int i = 0; i < 15; ++i)
    {
        float x = random.nextFloat() * bounds.getWidth();
        float width = 1.0f + random.nextFloat() * 3.0f;
        g.setColour(woodDark.withAlpha(0.4f + random.nextFloat() * 0.3f));
        g.drawLine(x, 0, x + random.nextFloat() * 20.0f - 10.0f, bounds.getHeight(), width);
    }
}

static void drawMetalPanel(juce::Graphics& g, juce::Rectangle<int> area, bool withScrews = true)
{
    for (int y = area.getY(); y < area.getBottom(); y += 2)
    {
        float brightness = 0.2f + (y % 4) * 0.05f;
        g.setColour(juce::Colour(0xff2a2a2a).brighter(brightness));
        g.drawLine(area.getX(), y, area.getRight(), y, 1.0f);
    }

    g.setColour(juce::Colour(0xff6a6a6a));
    g.drawRect(area, 2);
    g.setColour(juce::Colour(0xff1a1a1a));
    g.drawRect(area.reduced(2), 1);

    if (withScrews)
    {
        drawScrew(g, area.getX() + 8, area.getY() + 8);
        drawScrew(g, area.getRight() - 8, area.getY() + 8);
        drawScrew(g, area.getX() + 8, area.getBottom() - 8);
        drawScrew(g, area.getRight() - 8, area.getBottom() - 8);
    }
}

static void drawBandPanel(juce::Graphics& g, juce::Rectangle<int> area)
{
    g.setColour(juce::Colours::black.withAlpha(0.6f));
    g.fillRoundedRectangle(area.toFloat().translated(3, 3), 8.0f);

    juce::ColourGradient bandGradient(
        juce::Colour(0xff3d3d3d), area.getX(), area.getY(),
        juce::Colour(0xff2d2d2d), area.getX(), area.getBottom(), false);
    g.setGradientFill(bandGradient);
    g.fillRoundedRectangle(area.toFloat(), 8.0f);

    for (int y = area.getY(); y < area.getBottom(); y += 2)
    {
        float brightness = 0.1f + (y % 3) * 0.03f;
        g.setColour(juce::Colour(0xff2d2d2d).brighter(brightness));
        g.drawLine(area.getX() + 5, y, area.getRight() - 5, y, 1.0f);
    }

    g.setColour(juce::Colour(0xff5a5a5a));
    g.drawRoundedRectangle(area.toFloat(), 8.0f, 2.0f);
    g.setColour(juce::Colour(0xff1a1a1a));
    g.drawRoundedRectangle(area.toFloat().reduced(2), 8.0f, 1.0f);

    drawScrew(g, area.getX() + 10, area.getY() + 10);
    drawScrew(g, area.getRight() - 10, area.getY() + 10);
}

static void drawBrassPlate(juce::Graphics& g, juce::Rectangle<int> area, const juce::String& text)
{
    g.setColour(juce::Colours::black.withAlpha(0.6f));
    g.fillRoundedRectangle(area.toFloat().translated(2, 2), 4.0f);

    juce::ColourGradient plateGradient(
        juce::Colour(0xffc9a961), area.getX(), area.getY(),
        juce::Colour(0xff9d7a3a), area.getX(), area.getBottom(), false);
    g.setGradientFill(plateGradient);
    g.fillRoundedRectangle(area.toFloat(), 4.0f);

    g.setColour(juce::Colour(0xff7a5a2a));
    g.drawRoundedRectangle(area.toFloat(), 4.0f, 1.5f);

    g.setColour(juce::Colour(0xffffe8b3).withAlpha(0.4f));
    g.drawLine(area.getX() + 4, area.getY() + 2, area.getRight() - 4, area.getY() + 2, 1.0f);

    float screwY = area.getCentreY();
    drawScrew(g, area.getX() + 6, screwY);
    drawScrew(g, area.getRight() - 6, screwY);

    g.setFont(juce::Font("Arial", 10.0f, juce::Font::bold));
    g.setColour(juce::Colours::black.withAlpha(0.9f));
    g.drawText(text, area.translated(0, 1).reduced(2, 0), juce::Justification::centred);
    g.setColour(juce::Colour(0xff3a2a0a));
    g.drawText(text, area.reduced(2, 0), juce::Justification::centred);
    g.setColour(juce::Colour(0xffffebb3).withAlpha(0.4f));
    g.drawText(text, area.translated(0, -0.5f).reduced(2, 0), juce::Justification::centred);
}

//==============================================================================
ParametricEQAudioProcessorEditor::ParametricEQAudioProcessorEditor(ParametricEQAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setSize(800, 700);
    juce::LookAndFeel::setDefaultLookAndFeel(&customLookAndFeel);

    addAndMakeVisible(audioProcessor.getFFTAnalyzer());

    presetLabel.setText("Presets:", juce::dontSendNotification);
    presetLabel.setJustificationType(juce::Justification::centredRight);
    presetLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    presetLabel.setFont(juce::Font("Arial", 15.0f, juce::Font::bold));
    addAndMakeVisible(presetLabel);

    presetBox.setTextWhenNothingSelected("Select Preset...");
    presetBox.onChange = [this] { loadSelectedPreset(); };
    addAndMakeVisible(presetBox);

    saveButton.setButtonText("Save");
    saveButton.onClick = [this] { saveCurrentPreset(); };
    saveButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff00d4ff));
    saveButton.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
    addAndMakeVisible(saveButton);

    loadButton.setButtonText("Load");
    loadButton.onClick = [this] { loadUserPreset(); };
    loadButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff00d4ff));
    loadButton.setColour(juce::TextButton::textColourOffId, juce::Colours::black);
    addAndMakeVisible(loadButton);

    updatePresetBox();

    // Setup sliders con lambda helper
    auto setupBand = [this](juce::Slider& freq, juce::Slider& gain, juce::Slider* q,
        const juce::String& freqId, const juce::String& gainId, const juce::String& qId,
        juce::Colour colour,
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& freqAtt,
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& gainAtt,
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& qAtt)
        {
            setupSlider(freq, colour);
            freq.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 75, 24);
            setupSlider(gain, colour);
            gain.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 75, 24);

            freqAtt.reset(new juce::AudioProcessorValueTreeState::SliderAttachment(audioProcessor.parameters, freqId, freq));
            gainAtt.reset(new juce::AudioProcessorValueTreeState::SliderAttachment(audioProcessor.parameters, gainId, gain));

            if (q != nullptr)
            {
                setupSlider(*q, colour);
                q->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 75, 24);
                qAtt.reset(new juce::AudioProcessorValueTreeState::SliderAttachment(audioProcessor.parameters, qId, *q));
            }
        };

    setupBand(lowShelfFreqSlider, lowShelfGainSlider, nullptr, "lowShelfFreq", "lowShelfGain", "",
        juce::Colours::red, lowShelfFreqAtt, lowShelfGainAtt, peak1QAtt);
    setupBand(peak1FreqSlider, peak1GainSlider, &peak1QSlider, "peak1Freq", "peak1Gain", "peak1Q",
        juce::Colours::orange, peak1FreqAtt, peak1GainAtt, peak1QAtt);
    setupBand(peak2FreqSlider, peak2GainSlider, &peak2QSlider, "peak2Freq", "peak2Gain", "peak2Q",
        juce::Colours::yellow, peak2FreqAtt, peak2GainAtt, peak2QAtt);
    setupBand(peak3FreqSlider, peak3GainSlider, &peak3QSlider, "peak3Freq", "peak3Gain", "peak3Q",
        juce::Colours::lightgreen, peak3FreqAtt, peak3GainAtt, peak3QAtt);
    setupBand(highShelfFreqSlider, highShelfGainSlider, nullptr, "highShelfFreq", "highShelfGain", "",
        juce::Colours::cyan, highShelfFreqAtt, highShelfGainAtt, peak1QAtt);
}

ParametricEQAudioProcessorEditor::~ParametricEQAudioProcessorEditor()
{
    juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
}

//==============================================================================
void ParametricEQAudioProcessorEditor::setupSlider(juce::Slider& slider, juce::Colour colour)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 18);
    slider.setColour(juce::Slider::thumbColourId, colour);
    slider.setColour(juce::Slider::rotarySliderFillColourId, colour);
    addAndMakeVisible(slider);
}

void ParametricEQAudioProcessorEditor::setupLabel(juce::Label& label, const juce::String& text)
{
    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, juce::Colours::white);
    label.setFont(juce::Font("Arial", 13.0f, juce::Font::bold));
}

//==============================================================================
void ParametricEQAudioProcessorEditor::paint(juce::Graphics& g)
{
    using namespace UIConstants;

    auto bounds = getLocalBounds();

    // Texture legno
    drawWoodTexture(g, bounds);

    // FFT Panel
    auto fftArea = bounds.removeFromTop(FFT_HEIGHT + 5).reduced(8, 8);
    drawMetalPanel(g, fftArea, true);

    // Preset Panel
    bounds.removeFromTop(5);
    auto presetArea = bounds.removeFromTop(PRESET_HEIGHT).reduced(10, 5);
    juce::Colour woodDark(0xff1a0f08);
    g.setColour(woodDark);
    g.fillRoundedRectangle(presetArea.toFloat(), 5.0f);
    g.setColour(juce::Colour(0xff1a1a1a));
    g.drawRoundedRectangle(presetArea.toFloat(), 5.0f, 1.5f);

    // Titolo
    bounds.removeFromTop(5);
    auto titleArea = bounds.removeFromTop(TITLE_HEIGHT);
    g.setFont(juce::Font("Arial", 36.0f, juce::Font::bold));
    g.setColour(juce::Colours::black.withAlpha(0.8f));
    g.drawText("5-BAND PARAMETRIC EQ", titleArea.translated(0, 2), juce::Justification::centred);
    g.setColour(juce::Colour(0xffd4a574));
    g.drawText("5-BAND PARAMETRIC EQ", titleArea, juce::Justification::centred);
    g.setColour(juce::Colour(0xffffe8cc).withAlpha(0.3f));
    g.drawText("5-BAND PARAMETRIC EQ", titleArea.translated(0, -1), juce::Justification::centred);

    // Pannelli bande
    int bandWidth = getWidth() / 5;
    auto bandsArea = bounds;

    const juce::String bandNames[] = { "LOW SHELF", "LOW-MID", "MID", "HIGH-MID", "HIGH SHELF" };

    for (int i = 0; i < 5; ++i)
    {
        auto bandArea = juce::Rectangle<int>(
            i * bandWidth + 10,
            bandsArea.getY() + BAND_TOP_SPACING,
            bandWidth - 20,
            bandsArea.getHeight() - BAND_TOP_SPACING - 20  // <-- AUMENTATO DA 10 A 20
        );

        drawBandPanel(g, bandArea);

        // Targhetta nome banda
        auto plateArea = juce::Rectangle<int>(
            bandArea.getX() + 15,
            bandArea.getBottom() - 75, 
            bandArea.getWidth() - 30,
            28
        );;
        drawBrassPlate(g, plateArea, bandNames[i]);
    }

    // Targhettine parametri
    int numParams[] = { 2, 3, 3, 3, 2 };  // Numero parametri per banda
    const juce::String paramNames[] = { "FREQ", "GAIN", "Q" };

    auto paramBaseArea = getLocalBounds();
    paramBaseArea.removeFromTop(FFT_HEIGHT + 5 + PRESET_HEIGHT + 5 + TITLE_HEIGHT + 5);
    int startY = paramBaseArea.getY() + BAND_TOP_SPACING;

    for (int band = 0; band < 5; ++band)
    {
        int xCenter = band * bandWidth + bandWidth / 2;
        int yPos = startY;

        for (int param = 0; param < numParams[band]; ++param)
        {
            auto plateArea = juce::Rectangle<int>(
                xCenter - PLATE_WIDTH / 2,
                yPos + KNOB_SIZE + 22,
                PLATE_WIDTH,
                PLATE_HEIGHT
            );
            drawParameterPlate(g, plateArea, paramNames[param]);
            yPos += KNOB_SIZE + 20 + KNOB_SPACING;
        }
    }

    // Bordo legno
    juce::Colour woodLight(0xff4a2f1a);
    g.setColour(woodDark);
    g.drawRect(getLocalBounds(), 3);
    g.setColour(woodLight.withAlpha(0.3f));
    g.drawRect(getLocalBounds().reduced(3), 2);
}

void ParametricEQAudioProcessorEditor::resized()
{
    using namespace UIConstants;

    auto area = getLocalBounds();

    // FFT
    audioProcessor.getFFTAnalyzer().setBounds(area.removeFromTop(FFT_HEIGHT).reduced(10, 5));
    area.removeFromTop(5);

    // Preset
    auto presetArea = area.removeFromTop(PRESET_HEIGHT).reduced(10, 5);
    presetLabel.setBounds(presetArea.removeFromLeft(60));
    presetArea.removeFromLeft(5);
    presetBox.setBounds(presetArea.removeFromLeft(200));
    presetArea.removeFromLeft(10);
    saveButton.setBounds(presetArea.removeFromLeft(60));
    presetArea.removeFromLeft(5);
    loadButton.setBounds(presetArea.removeFromLeft(60));
    area.removeFromTop(5 + TITLE_HEIGHT + 5);

    // Bande
    int bandWidth = getWidth() / 5;

    auto positionBand = [&](juce::Slider& freq, juce::Slider& gain, juce::Slider* q)
        {
            auto bandArea = area.removeFromLeft(bandWidth);
            bandArea.removeFromTop(BAND_TOP_SPACING);

            freq.setBounds(bandArea.removeFromTop(KNOB_SIZE + 20).withSizeKeepingCentre(KNOB_SIZE, KNOB_SIZE));
            bandArea.removeFromTop(KNOB_SPACING);
            gain.setBounds(bandArea.removeFromTop(KNOB_SIZE + 20).withSizeKeepingCentre(KNOB_SIZE, KNOB_SIZE));

            if (q != nullptr)
            {
                bandArea.removeFromTop(KNOB_SPACING);
                q->setBounds(bandArea.removeFromTop(KNOB_SIZE + 20).withSizeKeepingCentre(KNOB_SIZE, KNOB_SIZE));
            }
        };

    positionBand(lowShelfFreqSlider, lowShelfGainSlider, nullptr);
    positionBand(peak1FreqSlider, peak1GainSlider, &peak1QSlider);
    positionBand(peak2FreqSlider, peak2GainSlider, &peak2QSlider);
    positionBand(peak3FreqSlider, peak3GainSlider, &peak3QSlider);
    positionBand(highShelfFreqSlider, highShelfGainSlider, nullptr);
}

//==============================================================================
void ParametricEQAudioProcessorEditor::updatePresetBox()
{
    presetBox.clear();
    int id = 1;

    presetBox.addSectionHeading("Factory Presets");
    for (const auto& preset : audioProcessor.getPresetManager().getFactoryPresets())
        presetBox.addItem(preset.name, id++);

    if (!audioProcessor.getPresetManager().getUserPresets().empty())
    {
        presetBox.addSectionHeading("User Presets");
        for (const auto& preset : audioProcessor.getPresetManager().getUserPresets())
            presetBox.addItem(preset.name, id++);
    }
}

void ParametricEQAudioProcessorEditor::loadSelectedPreset()
{
    auto selectedId = presetBox.getSelectedId();
    if (selectedId == 0) return;

    int factoryCount = (int)audioProcessor.getPresetManager().getFactoryPresets().size();

    if (selectedId <= factoryCount)
        audioProcessor.getPresetManager().loadPreset(audioProcessor.getPresetManager().getFactoryPresets()[selectedId - 1]);
    else
        audioProcessor.getPresetManager().loadPreset(audioProcessor.getPresetManager().getUserPresets()[selectedId - factoryCount - 1]);
}

void ParametricEQAudioProcessorEditor::saveCurrentPreset()
{
    auto* w = new juce::AlertWindow("Save Preset", "Enter preset name:", juce::AlertWindow::QuestionIcon);
    w->addTextEditor("name", "", "Preset Name:");
    w->addButton("OK", 1, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));

    w->enterModalState(true, juce::ModalCallbackFunction::create([this, w](int result)
        {
            if (result == 1)
            {
                auto presetName = w->getTextEditorContents("name");
                if (presetName.isNotEmpty())
                {
                    audioProcessor.getPresetManager().savePreset(presetName);
                    updatePresetBox();
                }
            }
            delete w;
        }), true);
}

void ParametricEQAudioProcessorEditor::loadUserPreset()
{
    loadSelectedPreset();
}