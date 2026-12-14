#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

namespace mds
{

namespace Palette
{
    inline const juce::Colour faceplate       { 0xFF181B1F };
    inline const juce::Colour panelBg         { 0xFF1F2329 };
    inline const juce::Colour panelBorder     { 0xFF343A44 };
    inline const juce::Colour railMetal       { 0xFF9EA5AE };
    inline const juce::Colour silkscreen      { 0xFFE2DFD5 };
    inline const juce::Colour silkscreenDim   { 0xFF8B929C };
    inline const juce::Colour amber           { 0xFFF2994A };
    inline const juce::Colour redLed          { 0xFFFF4040 };
    inline const juce::Colour greenLed        { 0xFF33E87A };
    inline const juce::Colour cyanLed         { 0xFF38D4FF };
    inline const juce::Colour oledBg          { 0xFF0A0D10 };
    inline const juce::Colour oledText        { 0xFF69F0AE };

    // Matrisequencer 250 / French Lab Palette
    inline const juce::Colour woodDark        { 0xFF3A2213 };
    inline const juce::Colour woodMid         { 0xFF5A3720 };
    inline const juce::Colour woodLight       { 0xFF73492D };
    inline const juce::Colour matrixBg        { 0xFF111316 };
    inline const juce::Colour matrixBezel     { 0xFF7A818A };
    inline const juce::Colour pinIvory        { 0xFFECE7DA };
    inline const juce::Colour pinRed          { 0xFFFF3B30 };
    inline const juce::Colour pinCyan         { 0xFF32C5FF };
    inline const juce::Colour pinGold         { 0xFFFFB03A };
}

class ModularLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ModularLookAndFeel();

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPosProportional,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& slider) override;

    void drawLinearSlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPos,
                          float minSliderPos,
                          float maxSliderPos,
                          juce::Slider::SliderStyle style,
                          juce::Slider& slider) override;

    void drawToggleButton(juce::Graphics& g,
                          juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override;

    void drawButtonBackground(juce::Graphics& g,
                              juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawComboBox(juce::Graphics& g,
                      int width, int height,
                      bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;

    juce::Font getComboBoxFont(juce::ComboBox& box) override;
    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override;

    static void drawLed(juce::Graphics& g,
                        juce::Rectangle<float> bounds,
                        juce::Colour colour,
                        bool isOn,
                        float intensity = 1.0f);

    static void drawPatchJack(juce::Graphics& g,
                              juce::Rectangle<float> bounds,
                              const juce::String& label,
                              juce::Colour ledColour,
                              bool ledOn);

    static void drawRackScrew(juce::Graphics& g, juce::Point<float> center, float radius);

    static void drawWoodCheek(juce::Graphics& g, juce::Rectangle<float> bounds, bool isLeft);

    static void drawGhielmettiPin(juce::Graphics& g,
                                  juce::Point<float> center,
                                  float radius,
                                  juce::Colour pinColour,
                                  bool isActivePlayhead);

    static void styleEditableReadout(juce::Label& label, juce::Colour textCol, float fontSize = 11.0f);
};

class DoubleClickEditableSlider : public juce::Slider
{
public:
    std::function<void()> onDoubleClickEdit;

    void mouseDoubleClick(const juce::MouseEvent& e) override
    {
        if (onDoubleClickEdit)
        {
            juce::Component::SafePointer<DoubleClickEditableSlider> safeThis(this);
            juce::MessageManager::callAsync([safeThis]
            {
                if (safeThis != nullptr && safeThis->onDoubleClickEdit)
                    safeThis->onDoubleClickEdit();
            });
        }
        else
        {
            juce::Slider::mouseDoubleClick(e);
        }
    }
};

class EditableReadoutLabel : public juce::Label
{
public:
    std::function<void(const juce::String&)> onCommitText;

    juce::TextEditor* createEditorComponent() override
    {
        class CommitTextEditor : public juce::TextEditor
        {
        public:
            using juce::TextEditor::TextEditor;

            bool keyPressed(const juce::KeyPress& key) override
            {
                const auto ch = key.getTextCharacter();
                if (key.isKeyCode(juce::KeyPress::returnKey) || ch == '\r' || ch == '\n' || ch == 3)
                {
                    returnPressed();
                    return true;
                }
                if (key.isKeyCode(juce::KeyPress::escapeKey))
                {
                    escapePressed();
                    return true;
                }
                return juce::TextEditor::keyPressed(key);
            }
        };

        auto* ed = new CommitTextEditor(getName());
        ed->applyFontToAllText(getLookAndFeel().getLabelFont(*this));
        copyAllExplicitColoursTo(*ed);
        ed->setColour(juce::TextEditor::textColourId, findColour(textWhenEditingColourId));
        ed->setColour(juce::TextEditor::backgroundColourId, findColour(backgroundWhenEditingColourId));
        ed->setColour(juce::TextEditor::focusedOutlineColourId, findColour(outlineWhenEditingColourId));
        ed->setReturnKeyStartsNewLine(false);
        ed->setEscapeAndReturnKeysConsumed(true);
        ed->setSelectAllWhenFocused(true);
        return ed;
    }

    void editorShown(juce::TextEditor* ed) override
    {
        if (ed != nullptr)
        {
            ed->setWantsKeyboardFocus(true);
            ed->grabKeyboardFocus();
            ed->selectAll();
        }
        juce::Label::editorShown(ed);
    }

    void textEditorReturnKeyPressed(juce::TextEditor& ed) override
    {
        const juce::String entered = ed.getText();
        hideEditor(true);
        if (onCommitText)
            onCommitText(entered);
    }

    void textEditorFocusLost(juce::TextEditor& ed) override
    {
        if (getCurrentTextEditor() == nullptr)
            return;
        const juce::String entered = ed.getText();
        hideEditor(true);
        if (onCommitText)
            onCommitText(entered);
    }
};

} // namespace mds
