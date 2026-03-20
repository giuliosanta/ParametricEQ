#pragma once

#include <JuceHeader.h>

class FFTAnalyzer : public juce::Component, private juce::Timer
{
public:
    FFTAnalyzer()
    {
        setOpaque (false);
        startTimerHz (30);
    }
    
    ~FFTAnalyzer() override
    {
        stopTimer();
    }
    
    void pushNextSampleIntoFifo (float sample)
    {
        if (fifoIndex == fftSize)
        {
            if (!nextFFTBlockReady)
            {
                std::fill (fftData.begin(), fftData.end(), 0.0f);
                std::copy (fifo.begin(), fifo.end(), fftData.begin());
                nextFFTBlockReady = true;
            }
            
            fifoIndex = 0;
        }
        
        fifo[(size_t) fifoIndex++] = sample;
    }
    
    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colours::black.withAlpha (0.3f));
        g.setColour (juce::Colours::lightblue);
        g.drawRect (getLocalBounds(), 1);
        drawFrame (g);
    }
    
    void resized() override
    {
    }

private:
    void timerCallback() override
    {
        if (nextFFTBlockReady)
        {
            drawNextFrameOfSpectrum();
            nextFFTBlockReady = false;
            repaint();
        }
    }
    
    void drawNextFrameOfSpectrum()
    {
        forwardFFT.performFrequencyOnlyForwardTransform (fftData.data());
        
        auto mindB = -100.0f;
        auto maxdB = 0.0f;
        
        for (int i = 0; i < scopeSize; ++i)
        {
            auto skewedProportionX = 1.0f - std::exp (std::log (1.0f - (float) i / (float) scopeSize) * 0.2f);
            auto fftDataIndex = juce::jlimit (0, fftSize / 2, (int) (skewedProportionX * (float) fftSize * 0.5f));
            auto level = juce::jmap (juce::jlimit (mindB, maxdB, juce::Decibels::gainToDecibels (fftData[(size_t) fftDataIndex])
                                                               - juce::Decibels::gainToDecibels ((float) fftSize)),
                                    mindB, maxdB, 0.0f, 1.0f);
            
            scopeData[(size_t) i] = level;
        }
    }
    
    void drawFrame (juce::Graphics& g)
    {
        auto width = getLocalBounds().getWidth();
        auto height = getLocalBounds().getHeight();
        
        g.setColour (juce::Colours::cyan.withAlpha (0.7f));
        
        for (int i = 1; i < scopeSize; ++i)
        {
            auto x1 = juce::jmap (i - 1, 0, scopeSize - 1, 0, width);
            auto y1 = juce::jmap (scopeData[(size_t) i - 1], 0.0f, 1.0f, (float) height, 0.0f);
            
            auto x2 = juce::jmap (i, 0, scopeSize - 1, 0, width);
            auto y2 = juce::jmap (scopeData[(size_t) i], 0.0f, 1.0f, (float) height, 0.0f);
            
            g.drawLine (x1, y1, x2, y2, 1.5f);
        }
    }
    
    static constexpr auto fftOrder = 11;
    static constexpr auto fftSize = 1 << fftOrder;
    static constexpr auto scopeSize = 512;
    
    juce::dsp::FFT forwardFFT { fftOrder };
    std::array<float, fftSize> fifo;
    std::array<float, fftSize * 2> fftData;
    int fifoIndex = 0;
    bool nextFFTBlockReady = false;
    std::array<float, scopeSize> scopeData;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FFTAnalyzer)
};