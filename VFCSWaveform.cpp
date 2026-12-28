#include "VFCSWaveform.h"

using namespace vfcs;

juce::Range<int> VFCSWaveform::view() const
{
    if (zoomed) return zoom;
    const int a = processor.capture.start();
    return { a, juce::jmax (a + 1, processor.capture.end()) };
}

int VFCSWaveform::sampleAt (float x) const
{
    const auto v = view();
    return v.getStart() + (int) (juce::jlimit (0.0f, 1.0f, x / (float) getWidth()) * (float) v.getLength());
}

float VFCSWaveform::xFor (int sample) const
{
    const auto v = view();
    return (float) (sample - v.getStart()) * (float) getWidth() / (float) juce::jmax (1, v.getLength());
}

void VFCSWaveform::paint (juce::Graphics& g)
{
    auto& capture = processor.capture;
    const juce::ScopedLock lock (capture.resizeLock);
    drawCard (g, getLocalBounds().toFloat(), 14.0f, colours::well);
    const double rate = capture.sampleRate();

    if (rate <= 0.0 || capture.end() == 0)
    {
        g.setColour (colours::dim);
        g.setFont (font (18.0f, false));
        g.drawText (juce::String::fromUTF8 (capture.recording.load() ? "Dale play en FL Studio y la voz se grabará sola"
                                                                     : "Pulsa REC y dale play en FL Studio"),
                    getLocalBounds(), juce::Justification::centred);
        return;
    }

    const auto v = view();
    const float mid = (float) getHeight() * 0.5f + 8.0f;
    if (v != cached || capture.revision.load() != cachedRevision || (int) peaks.size() != getWidth())
    {
        cached = v; cachedRevision = capture.revision.load();
        peaks.assign ((size_t) getWidth(), {});
        for (int x = 0; x < getWidth(); ++x)
        {
            const int a = sampleAt ((float) x), b = juce::jmin (capture.end(), juce::jmax (a + 1, sampleAt ((float) x + 1.0f)));
            if (a < b)
                peaks[(size_t) x] = juce::FloatVectorOperations::findMinAndMax (capture.data (0) + a, b - a);
        }
    }

    // Compases
    const double bar = rate * 60.0 / processor.hostBpm.load() * 4.0 * processor.sigNum.load() / processor.sigDen.load();
    const int stride = juce::jmax (1, (int) std::ceil (v.getLength() / bar / 16.0));
    g.setFont (font (11.0f, false));
    for (int n = (int) (v.getStart() / bar); n * bar < v.getEnd(); ++n)
    {
        if (n % stride != 0) continue;
        const float x = xFor ((int) (n * bar));
        g.setColour (colours::line.withAlpha (0.6f));
        g.drawVerticalLine ((int) x, 22.0f, (float) getHeight() - 4.0f);
        g.setColour (colours::dim);
        g.drawText (juce::String (n + 1), (int) x + 3, 4, 40, 16, juce::Justification::centredLeft);
    }

    g.setColour (colours::cyan.withAlpha (0.85f));
    for (int x = 2; x < getWidth() - 2; ++x)
    {
        const auto r = peaks[(size_t) x];
        g.drawVerticalLine (x, mid - juce::jlimit (-1.0f, 1.0f, r.getEnd()) * (mid - 34.0f),
                               mid - juce::jlimit (-1.0f, 1.0f, r.getStart()) * (mid - 34.0f) + 1.0f);
    }

    // Zonas pintadas: cada efecto con su color; los nombres se escalonan
    for (int i = 0; i < numEffects; ++i)
    {
        const juce::Colour colour (effects[i].colour);
        const auto& lane = processor.lanes[(size_t) i];
        for (int n = 0; n < lane.getNumRanges(); ++n)
        {
            const float x1 = xFor (lane.getRange (n).getStart()), x2 = xFor (lane.getRange (n).getEnd());
            g.setColour (colour.withAlpha (0.16f));
            g.fillRect (x1, 24.0f, x2 - x1, (float) getHeight() - 28.0f);
            g.setColour (colour);
            g.fillRect (x1, (float) getHeight() - 8.0f - 5.0f * (float) i, x2 - x1, 3.0f);
            g.setFont (font (11.0f));
            g.drawText (effects[i].name, (int) x1 + 4, 26 + 14 * i, 90, 14, juce::Justification::centredLeft);
        }
    }

    if (! drag.isEmpty())
    {
        g.setColour ((erasing ? colours::dim : colours::text).withAlpha (0.25f));
        g.fillRect (xFor (drag.getStart()), 24.0f, xFor (drag.getEnd()) - xFor (drag.getStart()), (float) getHeight() - 28.0f);
    }
    if (capture.playing.load())
    {
        g.setColour (capture.recording.load() ? juce::Colour (0xffff6b81) : colours::text);
        g.fillRect (xFor (capture.position.load()), 20.0f, 2.0f, (float) getHeight() - 22.0f);
    }
}

void VFCSWaveform::mouseDown (const juce::MouseEvent& e)
{
    anchor = sampleAt (e.position.x);
    drag = {};
}

void VFCSWaveform::mouseDrag (const juce::MouseEvent& e)
{
    if (processor.capture.end() == 0) return;
    drag = juce::Range<int>::between (anchor, sampleAt (e.position.x));
    repaint();
}

void VFCSWaveform::mouseUp (const juce::MouseEvent& e)
{
    processor.paintRange (drag, brush, erasing || e.mods.isRightButtonDown());
    drag = {};
    processor.update();
    repaint();
}

void VFCSWaveform::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int a = processor.capture.start(), b = processor.capture.end();
    if (b - a <= getWidth() || juce::approximatelyEqual (w.deltaY, 0.0f)) return;
    const int focus = sampleAt (e.position.x);
    const int length = juce::jlimit (getWidth(), b - a, (int) ((float) view().getLength() * (w.deltaY > 0 ? 0.8f : 1.25f)));
    const int start = juce::jlimit (a, b - length, focus - (int) (e.position.x / (float) getWidth() * (float) length));
    zoom = { start, start + length };
    zoomed = length < b - a;
    repaint();
}
