#pragma once
#include "PluginProcessor.h"

class DrankEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DrankEditor (DrankProcessor&);
    ~DrankEditor() override = default;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    void timerCallback() override;
    float getAmount() const;
    void setAmount (float v);
    bool onKnob (juce::Point<float> p) const;

    DrankProcessor& proc;
    float shown = 0.0f;       // az animáció simított értéke
    float phase = 0.0f;
    float dragStartValue = 0.0f;
    bool dragging = false;

    const juce::Point<float> knobC { 190.0f, 478.0f };
    const float knobR = 62.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrankEditor)
};
