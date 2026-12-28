#pragma once
#include <juce_dsp/juce_dsp.h>
using Audio = juce::AudioBuffer<float>;

// Repite el primer corte (al tempo) durante toda la zona pintada.
struct StutterEngine
{
    static void process (Audio& b, double sr, double bpm, int rate, float fadeMs, float pan)
    {
        const int divisions[] = { 2, 4, 8, 16, 32, 64 };
        const int len = b.getNumSamples();
        const int slice = juce::jlimit (1, len, juce::roundToInt (sr * 240.0 / juce::jmax (20.0, bpm) / divisions[rate]));
        const int edge = juce::jmin (slice / 4, (int) (0.002 * sr));
        const int fadeIn = juce::jlimit (edge, slice / 2, (int) (fadeMs * 0.001 * sr));
        Audio first (2, slice);
        for (int c = 0; c < 2; ++c)
        {
            first.copyFrom (c, 0, b, c, 0, slice);
            first.applyGainRamp (c, 0, fadeIn, 0.0f, 1.0f);
            first.applyGainRamp (c, slice - edge, edge, 1.0f, 0.0f);
            for (int at = 0; at < len; at += slice)
                b.copyFrom (c, at, first, c, 0, juce::jmin (slice, len - at));
            b.applyGain (c, 0, len, c == 0 ? juce::jmin (1.0f, 1.0f - pan) : juce::jmin (1.0f, 1.0f + pan));
        }
    }
};
