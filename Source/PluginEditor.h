#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "FFTAnalyzer.h"
#include "CustomLookAndFeel.h"

class ParametricEQAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    ParametricEQAudioProcessorEditor(ParametricEQAudioProcessor&);
    ~ParametricEQAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    ParametricEQAudioProcessor& audioProcessor;

    void setupSlider(juce::Slider& slider, juce::Colour colour);
    void setupLabel(juce::Label& label, const juce::String& text);

    // Preset functions
    void updatePresetBox();
    void loadSelectedPreset();
    void saveCurrentPreset();
    void loadUserPreset();

    juce::Label titleLabel;

    // Preset Controls
    juce::ComboBox presetBox;
    juce::TextButton saveButton;
    juce::TextButton loadButton;
    juce::Label presetLabel;

    // Low Shelf
    juce::Slider lowShelfFreqSlider, lowShelfGainSlider;
    juce::Label lowShelfLabel;
    juce::Label lowShelfFreqLabel, lowShelfGainLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lowShelfFreqAtt, lowShelfGainAtt;

    // Peak 1
    juce::Slider peak1FreqSlider, peak1GainSlider, peak1QSlider;
    juce::Label peak1Label;
    juce::Label peak1FreqLabel, peak1GainLabel, peak1QLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> peak1FreqAtt, peak1GainAtt, peak1QAtt;

    // Peak 2
    juce::Slider peak2FreqSlider, peak2GainSlider, peak2QSlider;
    juce::Label peak2Label;
    juce::Label peak2FreqLabel, peak2GainLabel, peak2QLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> peak2FreqAtt, peak2GainAtt, peak2QAtt;

    // Peak 3
    juce::Slider peak3FreqSlider, peak3GainSlider, peak3QSlider;
    juce::Label peak3Label;
    juce::Label peak3FreqLabel, peak3GainLabel, peak3QLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> peak3FreqAtt, peak3GainAtt, peak3QAtt;

    // High Shelf
    juce::Slider highShelfFreqSlider, highShelfGainSlider;
    juce::Label highShelfLabel;
    juce::Label highShelfFreqLabel, highShelfGainLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> highShelfFreqAtt, highShelfGainAtt;

    CustomLookAndFeel customLookAndFeel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ParametricEQAudioProcessorEditor)
};