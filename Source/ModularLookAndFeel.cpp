#include "ModularLookAndFeel.h"
#include <cmath>

namespace mds
{

ModularLookAndFeel::ModularLookAndFeel()
{
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF121519));
    setColour(juce::ComboBox::textColourId, Palette::silkscreen);
    setColour(juce::ComboBox::outlineColourId, Palette::panelBorder);
    setColour(juce::ComboBox::arrowColourId, Palette::amber);

    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xFF1A1E24));
    setColour(juce::PopupMenu::textColourId, Palette::silkscreen);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Palette::amber.withAlpha(0.28f));
    setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);

    setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF262B33));
    setColour(juce::TextButton::textColourOffId, Palette::silkscreen);
    setColour(juce::TextButton::textColourOnId, juce::Colours::white);

    setColour(juce::TextEditor::highlightColourId, Palette::amber.withAlpha(0.35f));
    setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    setColour(juce::CaretComponent::caretColourId, Palette::amber);
}

void ModularLookAndFeel::drawRotarySlider(juce::Graphics& g,
                                          int x, int y, int width, int height,
                                          float sliderPosProportional,
                                          float rotaryStartAngle,
                                          float rotaryEndAngle,
                                          juce::Slider& slider)
{
    const float radius = std::min(static_cast<float>(width), static_cast<float>(height)) * 0.5f - 4.0f;
    if (radius <= 4.0f)
        return;

    const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    const bool isCreamKnob = slider.getProperties().getWithDefault("creamKnob", false);
    const juce::Colour accentCol = slider.findColour(juce::Slider::rotarySliderFillColourId);

    // Dial tick marks
    constexpr int numTicks = 11;
    for (int i = 0; i < numTicks; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        const float tickAngle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const float rInner = radius + 1.0f;
        const float rOuter = radius + (i % 5 == 0 ? 4.2f : 2.6f);
        const float x1 = cx + std::sin(tickAngle) * rInner;
        const float y1 = cy - std::cos(tickAngle) * rInner;
        const float x2 = cx + std::sin(tickAngle) * rOuter;
        const float y2 = cy - std::cos(tickAngle) * rOuter;
        g.setColour(Palette::silkscreenDim.withAlpha(i % 5 == 0 ? 0.75f : 0.45f));
        g.drawLine(x1, y1, x2, y2, 1.0f);
    }

    // Active value arc
    juce::Path arcPath;
    arcPath.addCentredArc(cx, cy, radius + 1.5f, radius + 1.5f, 0.0f, rotaryStartAngle, angle, true);
    g.setColour(accentCol.withAlpha(0.85f));
    g.strokePath(arcPath, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Drop shadow
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillEllipse(cx - radius + 1.2f, cy - radius + 2.2f, radius * 2.0f, radius * 2.0f);

    // Outer metallic skirt
    juce::ColourGradient skirtGrad(
        juce::Colour(0xFF424852), cx - radius, cy - radius,
        juce::Colour(0xFF14171C), cx + radius, cy + radius, false);
    g.setGradientFill(skirtGrad);
    g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

    // Inner Bakelite / Davies cap
    const float capRadius = radius * 0.78f;
    const juce::Colour capTop = isCreamKnob ? juce::Colour(0xFFE6E1D3) : juce::Colour(0xFF2D323A);
    const juce::Colour capBot = isCreamKnob ? juce::Colour(0xFFBDB6A4) : juce::Colour(0xFF181B20);
    juce::ColourGradient capGrad(capTop, cx - capRadius, cy - capRadius,
                                 capBot, cx + capRadius, cy + capRadius, false);
    g.setGradientFill(capGrad);
    g.fillEllipse(cx - capRadius, cy - capRadius, capRadius * 2.0f, capRadius * 2.0f);

    g.setColour(juce::Colours::white.withAlpha(isCreamKnob ? 0.35f : 0.10f));
    g.drawEllipse(cx - capRadius, cy - capRadius, capRadius * 2.0f, capRadius * 2.0f, 0.9f);

    // Pointer line
    const float ptrInner = capRadius * 0.18f;
    const float ptrOuter = capRadius * 0.92f;
    const float px1 = cx + std::sin(angle) * ptrInner;
    const float py1 = cy - std::cos(angle) * ptrInner;
    const float px2 = cx + std::sin(angle) * ptrOuter;
    const float py2 = cy - std::cos(angle) * ptrOuter;

    g.setColour(isCreamKnob ? juce::Colour(0xFF1C1E22) : accentCol);
    g.drawLine(px1, py1, px2, py2, 2.2f);
}

void ModularLookAndFeel::drawLinearSlider(juce::Graphics& g,
                                          int x, int y, int width, int height,
                                          float sliderPos,
                                          float /*minSliderPos*/,
                                          float /*maxSliderPos*/,
                                          juce::Slider::SliderStyle /*style*/,
                                          juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                         static_cast<float>(width), static_cast<float>(height)).reduced(1.0f, 3.0f);

    g.setColour(juce::Colour(0xFF0C0E12));
    g.fillRoundedRectangle(bounds, 2.5f);
    g.setColour(Palette::panelBorder);
    g.drawRoundedRectangle(bounds, 2.5f, 0.9f);

    const juce::Colour fillCol = slider.findColour(juce::Slider::trackColourId);
    const float clampedPos = std::clamp(sliderPos, bounds.getX() + 1.0f, bounds.getRight() - 1.0f);
    const float fillW = std::max(0.0f, clampedPos - bounds.getX() - 1.0f);

    if (fillW > 0.5f)
    {
        auto fillRect = juce::Rectangle<float>(bounds.getX() + 1.0f, bounds.getY() + 1.0f,
                                               fillW, bounds.getHeight() - 2.0f);
        g.setColour(fillCol.withAlpha(0.55f));
        g.fillRoundedRectangle(fillRect, 1.8f);
    }

    // Bright vertical cursor cap
    g.setColour(fillCol.brighter(0.35f));
    g.fillRoundedRectangle(clampedPos - 1.5f, bounds.getY() + 0.5f, 3.0f, bounds.getHeight() - 1.0f, 1.0f);
}

void ModularLookAndFeel::drawToggleButton(juce::Graphics& g,
                                          juce::ToggleButton& button,
                                          bool shouldDrawButtonAsHighlighted,
                                          bool /*shouldDrawButtonAsDown*/)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(1.5f);
    const bool isOn = button.getToggleState();

    const juce::Colour onColour = button.findColour(juce::ToggleButton::tickColourId);
    const juce::Colour baseCol = isOn
                                     ? onColour.withAlpha(0.28f)
                                     : juce::Colour(0xFF22262D);

    g.setColour(shouldDrawButtonAsHighlighted ? baseCol.brighter(0.15f) : baseCol);
    g.fillRoundedRectangle(bounds, 3.0f);

    g.setColour(isOn ? onColour : Palette::panelBorder);
    g.drawRoundedRectangle(bounds, 3.0f, isOn ? 1.3f : 1.0f);

    // Small illuminated LED bar at top of tactile switch
    auto ledBar = bounds.removeFromTop(4.0f).reduced(5.0f, 1.0f);
    g.setColour(isOn ? onColour : juce::Colour(0xFF333842));
    g.fillRoundedRectangle(ledBar, 1.0f);

    g.setColour(isOn ? juce::Colours::white : Palette::silkscreenDim);
    g.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
    g.drawFittedText(button.getButtonText(), bounds.toNearestInt(), juce::Justification::centred, 1);
}

void ModularLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                              juce::Button& button,
                                              const juce::Colour& backgroundColour,
                                              bool shouldDrawButtonAsHighlighted,
                                              bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    juce::Colour col = backgroundColour;
    if (shouldDrawButtonAsDown)
        col = col.brighter(0.25f);
    else if (shouldDrawButtonAsHighlighted)
        col = col.brighter(0.12f);

    g.setColour(col);
    g.fillRoundedRectangle(bounds, 3.5f);

    g.setColour(Palette::panelBorder);
    g.drawRoundedRectangle(bounds, 3.5f, 1.0f);
}

void ModularLookAndFeel::drawComboBox(juce::Graphics& g,
                                      int width, int height,
                                      bool /*isButtonDown*/,
                                      int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                                      juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);
    g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle(bounds, 3.0f);

    g.setColour(box.findColour(juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle(bounds, 3.0f, 1.0f);

    const float arrowX = static_cast<float>(width) - 12.0f;
    const float arrowY = static_cast<float>(height) * 0.5f;
    juce::Path arrow;
    arrow.addTriangle(arrowX - 3.5f, arrowY - 2.0f,
                      arrowX + 3.5f, arrowY - 2.0f,
                      arrowX, arrowY + 3.0f);
    g.setColour(box.findColour(juce::ComboBox::arrowColourId));
    g.fillPath(arrow);
}

juce::Font ModularLookAndFeel::getComboBoxFont(juce::ComboBox&)
{
    return juce::Font(juce::FontOptions(11.5f, juce::Font::bold));
}

juce::Font ModularLookAndFeel::getTextButtonFont(juce::TextButton&, int /*buttonHeight*/)
{
    return juce::Font(juce::FontOptions(10.5f, juce::Font::bold));
}

void ModularLookAndFeel::drawLed(juce::Graphics& g,
                                 juce::Rectangle<float> bounds,
                                 juce::Colour colour,
                                 bool isOn,
                                 float intensity)
{
    const float r = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();

    if (isOn)
    {
        g.setColour(colour.withAlpha(0.28f * intensity));
        g.fillEllipse(c.x - r * 1.9f, c.y - r * 1.9f, r * 3.8f, r * 3.8f);
    }

    g.setColour(juce::Colour(0xFF0C0E11));
    g.fillEllipse(c.x - r - 1.0f, c.y - r - 1.0f, (r + 1.0f) * 2.0f, (r + 1.0f) * 2.0f);

    g.setColour(isOn ? colour : colour.withAlpha(0.18f));
    g.fillEllipse(c.x - r, c.y - r, r * 2.0f, r * 2.0f);

    if (isOn)
    {
        g.setColour(juce::Colours::white.withAlpha(0.65f));
        g.fillEllipse(c.x - r * 0.45f, c.y - r * 0.55f, r * 0.55f, r * 0.55f);
    }
}

void ModularLookAndFeel::drawPatchJack(juce::Graphics& g,
                                       juce::Rectangle<float> bounds,
                                       const juce::String& label,
                                       juce::Colour ledColour,
                                       bool ledOn)
{
    auto area = bounds;
    auto labelArea = area.removeFromBottom(13.0f);

    const float jackR = std::min(area.getWidth(), area.getHeight()) * 0.36f;
    const auto c = area.getCentre();

    // Chrome hex nut / ring
    g.setColour(juce::Colour(0xFF8C949E));
    g.fillEllipse(c.x - jackR, c.y - jackR, jackR * 2.0f, jackR * 2.0f);

    g.setColour(juce::Colour(0xFF282D34));
    g.fillEllipse(c.x - jackR * 0.72f, c.y - jackR * 0.72f, jackR * 1.44f, jackR * 1.44f);

    g.setColour(juce::Colour(0xFF07080A));
    g.fillEllipse(c.x - jackR * 0.42f, c.y - jackR * 0.42f, jackR * 0.84f, jackR * 0.84f);

    drawLed(g, juce::Rectangle<float>(c.x + jackR + 3.0f, c.y - 3.5f, 7.0f, 7.0f), ledColour, ledOn);

    g.setColour(Palette::silkscreenDim);
    g.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
    g.drawFittedText(label, labelArea.toNearestInt(), juce::Justification::centred, 1);
}

void ModularLookAndFeel::drawRackScrew(juce::Graphics& g, juce::Point<float> center, float radius)
{
    g.setColour(juce::Colour(0xFF5A6068));
    g.fillEllipse(center.x - radius, center.y - radius, radius * 2.0f, radius * 2.0f);
    g.setColour(juce::Colour(0xFF20242A));
    g.drawEllipse(center.x - radius, center.y - radius, radius * 2.0f, radius * 2.0f, 1.0f);
    g.drawLine(center.x - radius * 0.55f, center.y - radius * 0.3f,
               center.x + radius * 0.55f, center.y + radius * 0.3f, 1.4f);
}

void ModularLookAndFeel::drawWoodCheek(juce::Graphics& g, juce::Rectangle<float> bounds, bool isLeft)
{
    juce::ColourGradient woodGrad(
        Palette::woodMid, bounds.getX(), bounds.getY(),
        Palette::woodDark, bounds.getRight(), bounds.getY(), false);
    g.setGradientFill(woodGrad);
    g.fillRect(bounds);

    // Subtle vertical wood grain lines
    for (int i = 0; i < 6; ++i)
    {
        const float gx = bounds.getX() + 2.0f + static_cast<float>(i) * 2.4f;
        if (gx < bounds.getRight() - 1.0f)
        {
            g.setColour((i % 2 == 0 ? Palette::woodLight : Palette::woodDark).withAlpha(0.28f));
            g.drawLine(gx, bounds.getY(), gx, bounds.getBottom(), 1.0f);
        }
    }

    // Inner bevel highlight
    const float edgeX = isLeft ? bounds.getRight() - 1.0f : bounds.getX() + 1.0f;
    g.setColour(Palette::woodLight.withAlpha(0.45f));
    g.drawLine(edgeX, bounds.getY(), edgeX, bounds.getBottom(), 1.0f);

    // Top & bottom recessed chassis bolts
    drawRackScrew(g, { bounds.getCentreX(), bounds.getY() + 18.0f }, 4.2f);
    drawRackScrew(g, { bounds.getCentreX(), bounds.getBottom() - 18.0f }, 4.2f);
}

void ModularLookAndFeel::drawGhielmettiPin(juce::Graphics& g,
                                           juce::Point<float> center,
                                           float radius,
                                           juce::Colour pinColour,
                                           bool isActivePlayhead)
{
    if (isActivePlayhead)
    {
        g.setColour(pinColour.withAlpha(0.35f));
        g.fillEllipse(center.x - radius * 1.9f, center.y - radius * 1.9f, radius * 3.8f, radius * 3.8f);
    }

    // Drop shadow
    g.setColour(juce::Colours::black.withAlpha(0.65f));
    g.fillEllipse(center.x - radius + 1.0f, center.y - radius + 1.5f, radius * 2.0f, radius * 2.0f);

    // Outer collar
    g.setColour(pinColour.darker(0.45f));
    g.fillEllipse(center.x - radius, center.y - radius, radius * 2.0f, radius * 2.0f);

    // Inner 3D cap
    const float innerR = radius * 0.76f;
    juce::ColourGradient capGrad(pinColour.brighter(0.35f), center.x - innerR * 0.5f, center.y - innerR * 0.5f,
                                 pinColour.darker(0.15f), center.x + innerR, center.y + innerR, true);
    g.setGradientFill(capGrad);
    g.fillEllipse(center.x - innerR, center.y - innerR, innerR * 2.0f, innerR * 2.0f);

    // Specular highlight dot
    g.setColour(juce::Colours::white.withAlpha(0.65f));
    g.fillEllipse(center.x - innerR * 0.45f, center.y - innerR * 0.50f, innerR * 0.45f, innerR * 0.45f);
}

void ModularLookAndFeel::styleEditableReadout(juce::Label& label, juce::Colour textCol, float fontSize)
{
    label.setEditable(false, true, false);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::Font(juce::FontOptions(fontSize, juce::Font::bold)));
    label.setColour(juce::Label::backgroundColourId, juce::Colour(0xFF0E1115));
    label.setColour(juce::Label::outlineColourId, juce::Colour(0xFF303640));
    label.setColour(juce::Label::textColourId, textCol);
    label.setColour(juce::Label::backgroundWhenEditingColourId, juce::Colour(0xFF090C0F));
    label.setColour(juce::Label::outlineWhenEditingColourId, Palette::amber);
    label.setColour(juce::Label::textWhenEditingColourId, juce::Colours::white);
}

} // namespace mds
