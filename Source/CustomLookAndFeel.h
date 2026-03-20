#pragma once

#include <JuceHeader.h>

class CustomLookAndFeel : public juce::LookAndFeel_V4
{
public:
    CustomLookAndFeel()
    {
        setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffd4d4d4));
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
        float sliderPosProportional, float rotaryStartAngle,
        float rotaryEndAngle, juce::Slider& slider) override
    {
        auto radius = juce::jmin(width / 2, height / 2) - 4.0f;
        auto centreX = x + width * 0.5f;
        auto centreY = y + height * 0.5f;
        auto rx = centreX - radius;
        auto ry = centreY - radius;
        auto rw = radius * 2.0f;
        auto angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        // Ombra esterna
        g.setColour(juce::Colours::black.withAlpha(0.4f));
        g.fillEllipse(rx + 3, ry + 3, rw, rw);

        // Corpo del knob - gradiente metallico
        juce::ColourGradient metalGradient(
            juce::Colour(0xff4a4a4a), centreX - radius * 0.5f, centreY - radius * 0.5f,
            juce::Colour(0xff1a1a1a), centreX + radius * 0.5f, centreY + radius * 0.5f,
            true);
        metalGradient.addColour(0.3, juce::Colour(0xff6a6a6a));
        metalGradient.addColour(0.7, juce::Colour(0xff2a2a2a));

        g.setGradientFill(metalGradient);
        g.fillEllipse(rx, ry, rw, rw);

        // Bordo esterno metallico
        g.setColour(juce::Colour(0xff7a7a7a));
        g.drawEllipse(rx, ry, rw, rw, 2.0f);

        // Highlight superiore (luce)
        juce::Path highlight;
        highlight.addCentredArc(centreX, centreY, radius * 0.9f, radius * 0.9f,
            0.0f, juce::MathConstants<float>::pi * 1.2f,
            juce::MathConstants<float>::pi * 1.8f, true);
        g.setColour(juce::Colours::white.withAlpha(0.15f));
        g.strokePath(highlight, juce::PathStrokeType(3.0f));

        // Cerchi concentrici (dettaglio hardware)
        for (int i = 1; i <= 3; ++i)
        {
            float circleRadius = radius * (0.3f + i * 0.15f);
            g.setColour(juce::Colours::black.withAlpha(0.1f));
            g.drawEllipse(centreX - circleRadius, centreY - circleRadius,
                circleRadius * 2.0f, circleRadius * 2.0f, 0.5f);
        }

        // Indicatore (puntatore) - stile classico
        juce::Path pointer;
        auto pointerLength = radius * 0.7f;
        auto pointerThickness = 4.0f;

        // Corpo del puntatore
        pointer.addRoundedRectangle(-pointerThickness * 0.5f, -radius + 8.0f,
            pointerThickness, pointerLength, 2.0f);
        pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centreX, centreY));

        // Ombra del puntatore
        g.setColour(juce::Colours::black.withAlpha(0.3f));
        g.fillPath(pointer, juce::AffineTransform::translation(1, 1));

        // Puntatore principale
        auto& colour = slider.findColour(juce::Slider::rotarySliderFillColourId);
        juce::ColourGradient pointerGradient(
            colour.brighter(0.3f), centreX, centreY - radius,
            colour.darker(0.5f), centreX, centreY,
            false);
        g.setGradientFill(pointerGradient);
        g.fillPath(pointer);

        // Bordo del puntatore
        g.setColour(juce::Colours::black.withAlpha(0.5f));
        g.strokePath(pointer, juce::PathStrokeType(0.5f));

        // Cappuccio centrale
        auto capRadius = radius * 0.15f;

        // Ombra del cappuccio
        g.setColour(juce::Colours::black.withAlpha(0.4f));
        g.fillEllipse(centreX - capRadius + 1, centreY - capRadius + 1,
            capRadius * 2.0f, capRadius * 2.0f);

        // Gradiente del cappuccio
        juce::ColourGradient capGradient(
            juce::Colour(0xff3a3a3a), centreX, centreY - capRadius,
            juce::Colour(0xff1a1a1a), centreX, centreY + capRadius,
            false);
        g.setGradientFill(capGradient);
        g.fillEllipse(centreX - capRadius, centreY - capRadius,
            capRadius * 2.0f, capRadius * 2.0f);

        // Highlight sul cappuccio
        g.setColour(juce::Colours::white.withAlpha(0.3f));
        g.fillEllipse(centreX - capRadius * 0.5f, centreY - capRadius * 0.8f,
            capRadius, capRadius * 0.6f);
    }

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
        float sliderPos, float minSliderPos, float maxSliderPos,
        const juce::Slider::SliderStyle style, juce::Slider& slider) override
    {
        juce::LookAndFeel_V4::drawLinearSlider(g, x, y, width, height, sliderPos,
            minSliderPos, maxSliderPos, style, slider);
    }
};