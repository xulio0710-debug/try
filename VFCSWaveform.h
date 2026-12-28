#pragma once
#include "../PluginProcessor.h"
#include "VFCSLookAndFeel.h"

class VFCSWaveform : public juce::Component
{
public:
    explicit VFCSWaveform (VFCSProcessor& p) : processor (p) { setMouseCursor (juce::MouseCursor::CrosshairCursor); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override { zoomed = false; repaint(); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    int brush = 1;        // máscara de efectos seleccionados
    bool erasing = false;
private:
    juce::Range<int> view() const;
    int sampleAt (float x) const;
    float xFor (int sample) const;

    VFCSProcessor& processor;
    std::vector<juce::Range<float>> peaks;
    juce::Range<int> zoom, cached, drag;
    int cachedRevision = -1, anchor = 0;
    bool zoomed = false;
};
