#include "PluginEditor.h"

DrankEditor::DrankEditor (DrankProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    shown = getAmount();
    setSize (380, 610);
    startTimerHz (30);
}

float DrankEditor::getAmount() const
{
    return proc.apvts.getRawParameterValue ("drank")->load();
}

void DrankEditor::setAmount (float v)
{
    if (auto* p = proc.apvts.getParameter ("drank"))
        p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, v));
}

bool DrankEditor::onKnob (juce::Point<float> p) const
{
    return p.getDistanceFrom (knobC) <= knobR + 20.0f;
}

void DrankEditor::timerCallback()
{
    shown += (getAmount() - shown) * 0.3f;
    phase += 0.18f;
    repaint();
}

void DrankEditor::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float w = b.getWidth();
    const float a = shown;
    const float val = getAmount();
    const float pi = juce::MathConstants<float>::pi;
    constexpr float tableY = 360.0f;

    // háttér
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff230b3d), 0.0f, 0.0f,
                                             juce::Colour (0xff08030f), 0.0f, b.getBottom(), false));
    g.fillRect (b);

    g.setColour (juce::Colour (0xffc58bff));
    g.setFont (juce::Font (juce::FontOptions (24.0f, juce::Font::bold)));
    g.drawText ("PURPLE DRANK", juce::Rectangle<int> (0, 14, getWidth(), 30), juce::Justification::centred);

    // asztal
    g.setColour (juce::Colour (0xff160825));
    g.fillRect (0.0f, tableY, w, 40.0f);
    g.setColour (juce::Colour (0x44ffffff));
    g.drawLine (0.0f, tableY, w, tableY, 1.5f);

    // ---- pohár ----
    const float cx = 140.0f, cy = 150.0f;
    const float theta = a * juce::degreesToRadians (82.0f);

    juce::Path cup;
    cup.startNewSubPath (cx - 46.0f, cy - 66.0f);
    cup.lineTo (cx + 46.0f, cy - 66.0f);
    cup.lineTo (cx + 34.0f, cy + 66.0f);
    cup.lineTo (cx - 34.0f, cy + 66.0f);
    cup.closeSubPath();
    cup = cup.createPathWithRoundedCorners (5.0f);
    const auto rot = juce::AffineTransform::rotation (theta, cx, cy);

    // a pohár jobb felső pereme (innen folyik ki)
    const float rimX = cx + 46.0f * std::cos (theta) + 66.0f * std::sin (theta);
    const float rimY = cy + 46.0f * std::sin (theta) - 66.0f * std::cos (theta);
    const float baseY = cy + 66.0f - 0.78f * 132.0f;
    const float surfaceY = juce::jmax (baseY, rimY + 2.0f);
    const float pour = juce::jlimit (0.0f, 1.0f, (rimY + 2.0f - baseY) / 70.0f);

    // folyadék a pohárban
    g.saveState();
    g.reduceClipRegion (cup, rot);
    juce::Path liquid;
    liquid.startNewSubPath (cx - 120.0f, surfaceY);
    for (float x = cx - 120.0f; x <= cx + 120.0f; x += 4.0f)
        liquid.lineTo (x, surfaceY + std::sin (x * 0.13f + phase) * 1.6f);
    liquid.lineTo (cx + 120.0f, cy + 200.0f);
    liquid.lineTo (cx - 120.0f, cy + 200.0f);
    liquid.closeSubPath();
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xe0c070ff), 0.0f, surfaceY,
                                             juce::Colour (0xf05a1a9a), 0.0f, surfaceY + 110.0f, false));
    g.fillPath (liquid);
    g.setColour (juce::Colour (0x88ffffff));
    g.drawLine (cx - 120.0f, surfaceY, cx + 120.0f, surfaceY, 1.5f);
    g.restoreState();

    // üveg
    juce::Path cupW (cup);
    cupW.applyTransform (rot);
    g.setColour (juce::Colour (0x14ffffff));
    g.fillPath (cupW);
    g.setColour (juce::Colour (0x99ffffff));
    g.strokePath (cupW, juce::PathStrokeType (2.0f));

    juce::Path hl;
    hl.startNewSubPath (cx - 36.0f, cy - 54.0f);
    hl.lineTo (cx - 27.0f, cy + 52.0f);
    hl.applyTransform (rot);
    g.setColour (juce::Colour (0x40ffffff));
    g.strokePath (hl, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // ---- kifolyó ital ----
    if (pour > 0.01f)
    {
        const float startX = rimX;
        const float startY = rimY + 1.0f;
        const float grav = 900.0f;
        const float tEnd = std::sqrt (2.0f * juce::jmax (1.0f, tableY - startY) / grav);
        const float vx = 30.0f + 40.0f * pour;
        const float landX = startX + vx * tEnd;

        // tócsa
        const float pr = 6.0f + 105.0f * pour;
        const float ph = 3.0f + 10.0f * pour;
        juce::Rectangle<float> puddle (landX - pr, tableY - ph * 0.4f, pr * 2.0f, ph);
        g.setColour (juce::Colour (0xe08a35d6));
        g.fillEllipse (puddle);
        g.setColour (juce::Colour (0x55ffffff));
        g.fillEllipse (puddle.reduced (pr * 0.35f, ph * 0.3f).translated (-pr * 0.1f, -ph * 0.1f));

        // hullámgyűrűk
        for (int k = 0; k < 2; ++k)
        {
            const float t = std::fmod (phase * 0.12f + 0.5f * (float) k, 1.0f);
            const float rr = 5.0f + 28.0f * t;
            g.setColour (juce::Colours::white.withAlpha ((1.0f - t) * 0.45f));
            g.drawEllipse (landX - rr, tableY + 1.0f - rr * 0.18f, rr * 2.0f, rr * 0.36f, 1.2f);
        }

        // sugár
        juce::Path stream;
        const int N = 24;
        for (int i = 0; i <= N; ++i)
        {
            const float f = (float) i / (float) N;
            const float t = tEnd * f;
            const float x = startX + vx * t + std::sin (phase * 1.7f + f * 6.0f) * 1.5f * f;
            const float y = startY + 0.5f * grav * t * t;
            if (i == 0) stream.startNewSubPath (x, y);
            else        stream.lineTo (x, y);
        }
        const float sw = 2.5f + 11.0f * pour;
        g.setColour (juce::Colour (0xdd9b3fe0));
        g.strokePath (stream, juce::PathStrokeType (sw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colour (0x66ffffff));
        g.strokePath (stream, juce::PathStrokeType (sw * 0.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                      juce::AffineTransform::translation (-sw * 0.2f, 0.0f));
    }

    // ---- gomb ----
    const float a0 = -0.75f * pi, a1 = 0.75f * pi;
    const float ang = a0 + (a1 - a0) * val;

    juce::Path track;
    track.addCentredArc (knobC.x, knobC.y, knobR + 10.0f, knobR + 10.0f, 0.0f, a0, a1, true);
    g.setColour (juce::Colour (0xff2a1245));
    g.strokePath (track, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (val > 0.001f)
    {
        juce::Path fill;
        fill.addCentredArc (knobC.x, knobC.y, knobR + 10.0f, knobR + 10.0f, 0.0f, a0, ang, true);
        g.setColour (juce::Colour (0x44c58bff));
        g.strokePath (fill, juce::PathStrokeType (12.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colour (0xffc58bff));
        g.strokePath (fill, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff5a3388), knobC.x - knobR * 0.3f, knobC.y - knobR * 0.5f,
                                             juce::Colour (0xff150a24), knobC.x, knobC.y + knobR, true));
    g.fillEllipse (knobC.x - knobR, knobC.y - knobR, knobR * 2.0f, knobR * 2.0f);
    g.setColour (juce::Colour (0xff7d4fb3));
    g.drawEllipse (knobC.x - knobR, knobC.y - knobR, knobR * 2.0f, knobR * 2.0f, 1.5f);

    const float px1 = knobC.x + std::sin (ang) * knobR * 0.35f;
    const float py1 = knobC.y - std::cos (ang) * knobR * 0.35f;
    const float px2 = knobC.x + std::sin (ang) * knobR * 0.85f;
    const float py2 = knobC.y - std::cos (ang) * knobR * 0.85f;
    g.setColour (juce::Colour (0xffe6d2ff));
    g.drawLine (px1, py1, px2, py2, 5.0f);

    g.setColour (juce::Colour (0xffc58bff));
    g.setFont (juce::Font (juce::FontOptions (16.0f, juce::Font::bold)));
    g.drawText ("DRANK  " + juce::String (juce::roundToInt (val * 100.0f)) + "%",
                juce::Rectangle<int> (0, (int) (knobC.y + knobR + 18.0f), getWidth(), 24),
                juce::Justification::centred);
}

void DrankEditor::mouseDown (const juce::MouseEvent& e)
{
    if (! onKnob (e.position)) return;

    dragging = true;
    dragStartValue = getAmount();
    if (auto* p = proc.apvts.getParameter ("drank"))
        p->beginChangeGesture();
}

void DrankEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging) return;
    setAmount (dragStartValue - (float) e.getDistanceFromDragStartY() / 200.0f);
}

void DrankEditor::mouseUp (const juce::MouseEvent&)
{
    if (! dragging) return;

    dragging = false;
    if (auto* p = proc.apvts.getParameter ("drank"))
        p->endChangeGesture();
}

void DrankEditor::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! onKnob (e.position)) return;

    if (auto* p = proc.apvts.getParameter ("drank"))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (0.0f);
        p->endChangeGesture();
    }
}

void DrankEditor::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (auto* p = proc.apvts.getParameter ("drank"))
    {
        p->beginChangeGesture();
        setAmount (getAmount() + wheel.deltaY * 0.25f);
        p->endChangeGesture();
    }
}
