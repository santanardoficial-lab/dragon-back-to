#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
namespace pal {
const juce::Colour pearl { 0xfff3f4f6 }, silver { 0xffbfc4cb }, steel { 0xff6d737c }, ink { 0xff101114 }, red { 0xffe3121b };
}
class DragonLook : public juce::LookAndFeel_V4 {
public:
    DragonLook() {
        setColour(juce::Slider::textBoxTextColourId, pal::ink);
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::white);
        setColour(juce::Slider::textBoxOutlineColourId, pal::silver);
        setColour(juce::ComboBox::backgroundColourId, juce::Colours::white);
        setColour(juce::ComboBox::textColourId, pal::ink);
        setColour(juce::ComboBox::arrowColourId, pal::ink);
        setColour(juce::ComboBox::outlineColourId, pal::steel);
        setColour(juce::PopupMenu::backgroundColourId, pal::pearl);
        setColour(juce::PopupMenu::textColourId, pal::ink);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, pal::red);
        setColour(juce::TextButton::textColourOffId, pal::ink);
        setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    }
    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override {
        auto area = juce::Rectangle<int>(x, y, w, h).toFloat().reduced(3);
        const float R = juce::jmin(area.getWidth(), area.getHeight()) * 0.5f;
        const auto c = area.getCentre();
        auto sq = juce::Rectangle<float>(R * 2, R * 2).withCentre(c);
        const bool big = R > 80;
        // Base cuadrada cromada con dial circular integrado.
        g.setGradientFill(juce::ColourGradient(juce::Colours::white, sq.getTopLeft(), pal::steel, sq.getBottomRight(), false));
        g.fillRoundedRectangle(sq, R * 0.28f);
        g.setColour(pal::red.withAlpha(0.8f)); g.drawRoundedRectangle(sq.reduced(1), R * 0.28f, big ? 3.0f : 1.2f);
        g.setColour(pal::ink); g.fillEllipse(sq.reduced(R * 0.1f));
        const float ang = a0 + pos * (a1 - a0);
        juce::Path track, value;
        track.addCentredArc(c.x, c.y, R * 0.8f, R * 0.8f, 0, a0, a1, true);
        value.addCentredArc(c.x, c.y, R * 0.8f, R * 0.8f, 0, a0, ang, true);
        g.setColour(juce::Colour(0xff3a3d43)); g.strokePath(track, juce::PathStrokeType(R * 0.08f));
        g.setColour(pal::red.withAlpha(0.3f)); g.strokePath(value, juce::PathStrokeType(R * 0.14f));
        g.setColour(pal::red); g.strokePath(value, juce::PathStrokeType(R * 0.07f));
        auto cap = juce::Rectangle<float>(R * 1.36f, R * 1.36f).withCentre(c);
        g.setGradientFill(juce::ColourGradient(juce::Colours::white, cap.getTopLeft(), pal::steel, cap.getBottomRight(), false));
        g.fillEllipse(cap);
        for (int i = 8; i > 0; --i) {   // metal pulido
            g.setColour(juce::Colours::white.withAlpha(0.18f));
            g.drawEllipse(cap.reduced(R * 0.075f * (float) i), 1.0f);
        }
        g.setColour(pal::red);
        g.drawLine({ c.getPointOnCircumference(R * 0.42f, ang), c.getPointOnCircumference(R * 0.62f, ang) }, juce::jmax(3.0f, R * 0.055f));
    }
    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float sliderPos, float, float,
                          juce::Slider::SliderStyle, juce::Slider&) override {
        const float cy = y + h * 0.5f, mid = x + w * 0.5f;
        g.setColour(pal::ink); g.fillRoundedRectangle((float) x, cy - 6, (float) w, 12, 6);
        g.setColour(pal::red); g.fillRect(juce::jmin(mid, sliderPos), cy - 3, std::abs(sliderPos - mid), 6.0f);
        auto t = juce::Rectangle<float>(30, 30).withCentre({ sliderPos, cy });
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xffff6a6a), t.getTopLeft(), juce::Colour(0xff7a0006), t.getBottomRight(), false));
        g.fillEllipse(t); g.setColour(juce::Colours::white); g.drawEllipse(t, 1.5f);
    }
    void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override {
        auto r = b.getLocalBounds().toFloat().reduced(2);
        const bool on = b.getToggleState();
        g.setGradientFill(juce::ColourGradient(on ? juce::Colour(0xffff4248) : juce::Colours::white, r.getTopLeft(),
                                               on ? juce::Colour(0xff9c0008) : pal::silver, r.getBottomLeft(), down));
        g.fillRoundedRectangle(r, 7);
        g.setColour(over ? pal::red : pal::steel); g.drawRoundedRectangle(r, 7, 1.6f);
    }
};
