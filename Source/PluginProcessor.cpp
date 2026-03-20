#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
ParametricEQAudioProcessor::ParametricEQAudioProcessor()
    : AudioProcessor(BusesProperties()
#if ! JucePlugin_IsMidiEffect
#if ! JucePlugin_IsSynth
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
#endif
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)
#endif
    )
    , parameters(*this, nullptr, juce::Identifier("ParametricEQ"), createParameterLayout())
{
    presetManager = std::make_unique<PresetManager>(parameters);
}

ParametricEQAudioProcessor::~ParametricEQAudioProcessor()
{
    presetManager.reset();  // Distruggi il preset manager prima di parameters
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout ParametricEQAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // ========== LOW SHELF ==========
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("lowShelfFreq", 1), "Low Shelf Freq",
        juce::NormalisableRange<float>(20.0f, 500.0f, 1.0f, 0.3f), 100.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("lowShelfGain", 1), "Low Shelf Gain",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f), 0.0f));

    // ========== PEAK 1 (Low-Mid) ==========
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("peak1Freq", 1), "Peak 1 Freq",
        juce::NormalisableRange<float>(200.0f, 2000.0f, 1.0f, 0.3f), 500.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("peak1Gain", 1), "Peak 1 Gain",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f), 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("peak1Q", 1), "Peak 1 Q",
        juce::NormalisableRange<float>(0.1f, 10.0f, 0.01f), 0.707f));

    // ========== PEAK 2 (Mid) ==========
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("peak2Freq", 1), "Peak 2 Freq",
        juce::NormalisableRange<float>(500.0f, 5000.0f, 1.0f, 0.3f), 1000.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("peak2Gain", 1), "Peak 2 Gain",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f), 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("peak2Q", 1), "Peak 2 Q",
        juce::NormalisableRange<float>(0.1f, 10.0f, 0.01f), 0.707f));

    // ========== PEAK 3 (High-Mid) ==========
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("peak3Freq", 1), "Peak 3 Freq",
        juce::NormalisableRange<float>(1000.0f, 10000.0f, 1.0f, 0.3f), 3000.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("peak3Gain", 1), "Peak 3 Gain",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f), 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("peak3Q", 1), "Peak 3 Q",
        juce::NormalisableRange<float>(0.1f, 10.0f, 0.01f), 0.707f));

    // ========== HIGH SHELF ==========
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("highShelfFreq", 1), "High Shelf Freq",
        juce::NormalisableRange<float>(2000.0f, 20000.0f, 1.0f, 0.3f), 8000.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("highShelfGain", 1), "High Shelf Gain",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f), 0.0f));

    return layout;
}

//==============================================================================
const juce::String ParametricEQAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool ParametricEQAudioProcessor::acceptsMidi() const
{
#if JucePlugin_WantsMidiInput
    return true;
#else
    return false;
#endif
}

bool ParametricEQAudioProcessor::producesMidi() const
{
#if JucePlugin_ProducesMidiOutput
    return true;
#else
    return false;
#endif
}

bool ParametricEQAudioProcessor::isMidiEffect() const
{
#if JucePlugin_IsMidiEffect
    return true;
#else
    return false;
#endif
}

double ParametricEQAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int ParametricEQAudioProcessor::getNumPrograms()
{
    return 1;
}

int ParametricEQAudioProcessor::getCurrentProgram()
{
    return 0;
}

void ParametricEQAudioProcessor::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String ParametricEQAudioProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void ParametricEQAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

//==============================================================================
void ParametricEQAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    lastSampleRate = sampleRate;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = samplesPerBlock;
    spec.numChannels = getTotalNumOutputChannels();

    lowShelfFilter.prepare(spec);
    peak1Filter.prepare(spec);
    peak2Filter.prepare(spec);
    peak3Filter.prepare(spec);
    highShelfFilter.prepare(spec);

    lowShelfFilter.reset();
    peak1Filter.reset();
    peak2Filter.reset();
    peak3Filter.reset();
    highShelfFilter.reset();

    updateFilters();
}

void ParametricEQAudioProcessor::releaseResources()
{
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool ParametricEQAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
#if JucePlugin_IsMidiEffect
    juce::ignoreUnused(layouts);
    return true;
#else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

#if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
#endif

    return true;
#endif
}
#endif

void ParametricEQAudioProcessor::updateFilters()
{
    // Low Shelf
    float lowShelfFreq = parameters.getRawParameterValue("lowShelfFreq")->load();
    float lowShelfGain = parameters.getRawParameterValue("lowShelfGain")->load();

    *lowShelfFilter.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf(
        lastSampleRate, lowShelfFreq, 0.707f, juce::Decibels::decibelsToGain(lowShelfGain));

    // Peak 1
    float peak1Freq = parameters.getRawParameterValue("peak1Freq")->load();
    float peak1Gain = parameters.getRawParameterValue("peak1Gain")->load();
    float peak1Q = parameters.getRawParameterValue("peak1Q")->load();

    *peak1Filter.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(
        lastSampleRate, peak1Freq, peak1Q, juce::Decibels::decibelsToGain(peak1Gain));

    // Peak 2
    float peak2Freq = parameters.getRawParameterValue("peak2Freq")->load();
    float peak2Gain = parameters.getRawParameterValue("peak2Gain")->load();
    float peak2Q = parameters.getRawParameterValue("peak2Q")->load();

    *peak2Filter.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(
        lastSampleRate, peak2Freq, peak2Q, juce::Decibels::decibelsToGain(peak2Gain));

    // Peak 3
    float peak3Freq = parameters.getRawParameterValue("peak3Freq")->load();
    float peak3Gain = parameters.getRawParameterValue("peak3Gain")->load();
    float peak3Q = parameters.getRawParameterValue("peak3Q")->load();

    *peak3Filter.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(
        lastSampleRate, peak3Freq, peak3Q, juce::Decibels::decibelsToGain(peak3Gain));

    // High Shelf
    float highShelfFreq = parameters.getRawParameterValue("highShelfFreq")->load();
    float highShelfGain = parameters.getRawParameterValue("highShelfGain")->load();

    *highShelfFilter.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf(
        lastSampleRate, highShelfFreq, 0.707f, juce::Decibels::decibelsToGain(highShelfGain));
}

void ParametricEQAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    updateFilters();

    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);

    // Processa in serie: Low Shelf → Peak1 → Peak2 → Peak3 → High Shelf
    lowShelfFilter.process(context);
    peak1Filter.process(context);
    peak2Filter.process(context);
    peak3Filter.process(context);
    highShelfFilter.process(context);

    // Invia i sample all'analizzatore FFT (downsampling per ridurre carico)
    if (buffer.getNumChannels() > 0)
    {
        auto* channelData = buffer.getReadPointer(0);

        // Prendi solo 1 sample ogni 4 per ridurre il carico
        for (auto i = 0; i < buffer.getNumSamples(); i += 4)
            pushSampleToFFT(channelData[i]);
    }
}

//==============================================================================
bool ParametricEQAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* ParametricEQAudioProcessor::createEditor()
{
    return new ParametricEQAudioProcessorEditor(*this);
}

//==============================================================================
void ParametricEQAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void ParametricEQAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName(parameters.state.getType()))
            parameters.replaceState(juce::ValueTree::fromXml(*xmlState));
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ParametricEQAudioProcessor();
}