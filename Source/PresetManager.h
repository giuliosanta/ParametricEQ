#pragma once

#include <JuceHeader.h>

class PresetManager
{
public:
    PresetManager (juce::AudioProcessorValueTreeState& apvts) : parameters (apvts)
    {
        loadFactoryPresets();
    }
    
    struct Preset
    {
        juce::String name;
        std::map<juce::String, float> values;
    };
    
    void savePreset (const juce::String& presetName)
    {
        Preset preset;
        preset.name = presetName;
        
        // Salva tutti i parametri
        for (auto* param : parameters.processor.getParameters())
        {
            if (auto* p = dynamic_cast<juce::AudioProcessorParameterWithID*> (param))
            {
                preset.values[p->paramID] = p->getValue();
            }
        }
        
        userPresets.push_back (preset);
        savePresetsToFile();
    }
    
    void loadPreset (const Preset& preset)
    {
        for (const auto& pair : preset.values)
        {
            if (auto* param = parameters.getParameter (pair.first))
            {
                param->setValueNotifyingHost (pair.second);
            }
        }
    }
    
    const std::vector<Preset>& getFactoryPresets() const { return factoryPresets; }
    const std::vector<Preset>& getUserPresets() const { return userPresets; }
    
private:
    juce::AudioProcessorValueTreeState& parameters;
    std::vector<Preset> factoryPresets;
    std::vector<Preset> userPresets;
    
    void loadFactoryPresets()
    {
        // Preset 1: Flat (Reset)
        factoryPresets.push_back ({
            "Flat",
            {
                {"lowShelfFreq", 0.16f}, {"lowShelfGain", 0.5f},
                {"peak1Freq", 0.12f}, {"peak1Gain", 0.5f}, {"peak1Q", 0.07f},
                {"peak2Freq", 0.11f}, {"peak2Gain", 0.5f}, {"peak2Q", 0.07f},
                {"peak3Freq", 0.11f}, {"peak3Gain", 0.5f}, {"peak3Q", 0.07f},
                {"highShelfFreq", 0.22f}, {"highShelfGain", 0.5f}
            }
        });
        
        // Preset 2: Bass Boost
        factoryPresets.push_back ({
            "Bass Boost",
            {
                {"lowShelfFreq", 0.16f}, {"lowShelfGain", 0.75f},  // +12dB
                {"peak1Freq", 0.12f}, {"peak1Gain", 0.44f}, {"peak1Q", 0.15f},  // -3dB, Q=2
                {"peak2Freq", 0.11f}, {"peak2Gain", 0.5f}, {"peak2Q", 0.07f},
                {"peak3Freq", 0.11f}, {"peak3Gain", 0.5f}, {"peak3Q", 0.07f},
                {"highShelfFreq", 0.22f}, {"highShelfGain", 0.5f}
            }
        });
        
        // Preset 3: Vocal Clarity
        factoryPresets.push_back ({
            "Vocal Clarity",
            {
                {"lowShelfFreq", 0.16f}, {"lowShelfGain", 0.38f},  // -6dB
                {"peak1Freq", 0.18f}, {"peak1Gain", 0.5f}, {"peak1Q", 0.07f},
                {"peak2Freq", 0.18f}, {"peak2Gain", 0.67f}, {"peak2Q", 0.25f},  // +8dB, Q=4
                {"peak3Freq", 0.11f}, {"peak3Gain", 0.5f}, {"peak3Q", 0.07f},
                {"highShelfFreq", 0.22f}, {"highShelfGain", 0.6f}  // +5dB
            }
        });
        
        // Preset 4: Telephone Effect
        factoryPresets.push_back ({
            "Telephone",
            {
                {"lowShelfFreq", 0.16f}, {"lowShelfGain", 0.17f},  // -16dB
                {"peak1Freq", 0.12f}, {"peak1Gain", 0.5f}, {"peak1Q", 0.07f},
                {"peak2Freq", 0.14f}, {"peak2Gain", 0.6f}, {"peak2Q", 0.2f},  // +5dB, Q=3
                {"peak3Freq", 0.11f}, {"peak3Gain", 0.5f}, {"peak3Q", 0.07f},
                {"highShelfFreq", 0.22f}, {"highShelfGain", 0.27f}  // -12dB
            }
        });
        
        // Preset 5: Bright
        factoryPresets.push_back ({
            "Bright",
            {
                {"lowShelfFreq", 0.16f}, {"lowShelfGain", 0.5f},
                {"peak1Freq", 0.12f}, {"peak1Gain", 0.5f}, {"peak1Q", 0.07f},
                {"peak2Freq", 0.11f}, {"peak2Gain", 0.5f}, {"peak2Q", 0.07f},
                {"peak3Freq", 0.16f}, {"peak3Gain", 0.63f}, {"peak3Q", 0.1f},  // +6dB
                {"highShelfFreq", 0.22f}, {"highShelfGain", 0.71f}  // +10dB
            }
        });
        
        // Preset 6: Warm
        factoryPresets.push_back ({
            "Warm",
            {
                {"lowShelfFreq", 0.16f}, {"lowShelfGain", 0.63f},  // +6dB
                {"peak1Freq", 0.14f}, {"peak1Gain", 0.54f}, {"peak1Q", 0.07f},  // +2dB
                {"peak2Freq", 0.11f}, {"peak2Gain", 0.5f}, {"peak2Q", 0.07f},
                {"peak3Freq", 0.11f}, {"peak3Gain", 0.5f}, {"peak3Q", 0.07f},
                {"highShelfFreq", 0.22f}, {"highShelfGain", 0.42f}  // -4dB
            }
        });
    }
    
    void savePresetsToFile()
    {
        auto presetsFile = getPresetsFile();
        juce::XmlElement xml ("UserPresets");
        
        for (const auto& preset : userPresets)
        {
            auto* presetXml = xml.createNewChildElement ("Preset");
            presetXml->setAttribute ("name", preset.name);
            
            for (const auto& pair : preset.values)
            {
                auto* paramXml = presetXml->createNewChildElement ("Param");
                paramXml->setAttribute ("id", pair.first);
                paramXml->setAttribute ("value", pair.second);
            }
        }
        
        xml.writeTo (presetsFile);
    }
    
    void loadPresetsFromFile()
    {
        auto presetsFile = getPresetsFile();
        if (!presetsFile.existsAsFile())
            return;
        
        auto xml = juce::XmlDocument::parse (presetsFile);
        if (xml == nullptr)
            return;
        
        userPresets.clear();
        
        for (auto* presetXml : xml->getChildIterator())
        {
            Preset preset;
            preset.name = presetXml->getStringAttribute ("name");
            
            for (auto* paramXml : presetXml->getChildIterator())
            {
                auto id = paramXml->getStringAttribute ("id");
                auto value = (float) paramXml->getDoubleAttribute ("value");
                preset.values[id] = value;
            }
            
            userPresets.push_back (preset);
        }
    }
    
    juce::File getPresetsFile()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
            .getChildFile ("ParametricEQ")
            .getChildFile ("UserPresets.xml");
    }
};