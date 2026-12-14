#include "PinMatrixComponent.h"
#include <algorithm>
#include <cmath>

namespace mds
{

PinMatrixComponent::PinMatrixComponent(juce::AudioProcessorValueTreeState& apvts)
    : apvtsRef(apvts)
{
}

void PinMatrixComponent::setDisplayState(int activeStep,
                                         int rootNote,
                                         int octave,
                                         ScaleType scale,
                                         int pitchRange,
                                         int startStep,
                                         int endStep)
{
    const bool changed = (activeStepIdx != activeStep ||
                          cachedRoot != rootNote ||
                          cachedOctave != octave ||
                          cachedScale != scale ||
                          cachedRange != pitchRange ||
                          cachedStartStep != startStep ||
                          cachedEndStep != endStep);

    activeStepIdx = activeStep;
    cachedRoot = rootNote;
    cachedOctave = octave;
    cachedScale = scale;
    cachedRange = pitchRange;
    cachedStartStep = startStep;
    cachedEndStep = endStep;

    if (changed)
        repaint();
    else
        repaint(); // keep in sync with APVTS step edits
}

int PinMatrixComponent::getTotalSteps() const
{
    const auto& intervals = getScaleIntervals(cachedScale);
    return std::max(1, static_cast<int>(intervals.size()) * std::clamp(cachedRange, 1, 3));
}

bool PinMatrixComponent::hitTestCell(juce::Point<int> pos, int& outCol, int& outDegree) const
{
    const float gridX = static_cast<float>(kRulerWidth);
    const float gridY = static_cast<float>(kLedRailHeight);
    const float gridW = static_cast<float>(getWidth()) - gridX;
    const float gridH = static_cast<float>(getHeight()) - gridY;

    if (pos.x < gridX || pos.x >= static_cast<float>(getWidth()) ||
        pos.y < gridY || pos.y >= static_cast<float>(getHeight()) ||
        gridW <= 0.0f || gridH <= 0.0f)
    {
        return false;
    }

    const int totalSteps = getTotalSteps();
    const int numRows = totalSteps + 1;
    const float colW = gridW / 16.0f;
    const float rowH = gridH / static_cast<float>(numRows);

    outCol = std::clamp(static_cast<int>((static_cast<float>(pos.x) - gridX) / colW), 0, 15);
    const int rowFromTop = std::clamp(static_cast<int>((static_cast<float>(pos.y) - gridY) / rowH), 0, numRows - 1);
    outDegree = totalSteps - rowFromTop;
    return true;
}

void PinMatrixComponent::setStepParam(int col, const char* suffix, float value)
{
    if (auto* param = apvtsRef.getParameter(MyDreamSequencerProcessor::stepParamId(col, suffix)))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost(param->convertTo0to1(value));
        param->endChangeGesture();
    }
}

void PinMatrixComponent::cyclePinMode(int col)
{
    const bool acc = (apvtsRef.getRawParameterValue(MyDreamSequencerProcessor::stepParamId(col, "accent"))->load() >= 0.5f);
    const bool sld = (apvtsRef.getRawParameterValue(MyDreamSequencerProcessor::stepParamId(col, "slide"))->load() >= 0.5f);

    if (!acc && !sld)
    {
        setStepParam(col, "accent", 1.0f);
        setStepParam(col, "slide", 0.0f);
    }
    else if (acc && !sld)
    {
        setStepParam(col, "accent", 0.0f);
        setStepParam(col, "slide", 1.0f);
    }
    else if (!acc && sld)
    {
        setStepParam(col, "accent", 1.0f);
        setStepParam(col, "slide", 1.0f);
    }
    else
    {
        setStepParam(col, "accent", 0.0f);
        setStepParam(col, "slide", 0.0f);
    }
    repaint();
}

void PinMatrixComponent::mouseDown(const juce::MouseEvent& e)
{
    int col = -1, degree = -1;
    if (!hitTestCell(e.getPosition(), col, degree))
        return;

    const bool gateOn = (apvtsRef.getRawParameterValue(MyDreamSequencerProcessor::stepParamId(col, "gate"))->load() >= 0.5f);
    if (e.mods.isPopupMenu() || e.mods.isCommandDown())
    {
        if (gateOn)
            cyclePinMode(col);
        return;
    }

    const int totalSteps = getTotalSteps();
    const float curPitch = apvtsRef.getRawParameterValue(MyDreamSequencerProcessor::stepParamId(col, "pitch"))->load();
    const int curDegree = std::clamp(static_cast<int>(std::round(curPitch * static_cast<float>(totalSteps))), 0, totalSteps);

    if (gateOn && curDegree == degree)
    {
        dragMode = DragMode::Erase;
        setStepParam(col, "gate", 0.0f);
    }
    else
    {
        dragMode = DragMode::Paint;
        setStepParam(col, "pitch", static_cast<float>(degree) / static_cast<float>(totalSteps));
        setStepParam(col, "gate", 1.0f);
    }
    repaint();
}

void PinMatrixComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (dragMode == DragMode::None)
        return;

    int col = -1, degree = -1;
    if (!hitTestCell(e.getPosition(), col, degree))
        return;

    hoverCol = col;
    hoverDegree = degree;

    const int totalSteps = getTotalSteps();
    if (dragMode == DragMode::Paint)
    {
        setStepParam(col, "pitch", static_cast<float>(degree) / static_cast<float>(totalSteps));
        setStepParam(col, "gate", 1.0f);
    }
    else if (dragMode == DragMode::Erase)
    {
        setStepParam(col, "gate", 0.0f);
    }
    repaint();
}

void PinMatrixComponent::mouseUp(const juce::MouseEvent&)
{
    dragMode = DragMode::None;
}

void PinMatrixComponent::mouseMove(const juce::MouseEvent& e)
{
    int col = -1, degree = -1;
    if (!hitTestCell(e.getPosition(), col, degree))
    {
        col = -1;
        degree = -1;
    }
    if (hoverCol != col || hoverDegree != degree)
    {
        hoverCol = col;
        hoverDegree = degree;
        repaint();
    }
}

void PinMatrixComponent::mouseExit(const juce::MouseEvent&)
{
    if (hoverCol != -1 || hoverDegree != -1)
    {
        hoverCol = -1;
        hoverDegree = -1;
        repaint();
    }
}

void PinMatrixComponent::paint(juce::Graphics& g)
{
    const float gridX = static_cast<float>(kRulerWidth);
    const float gridY = static_cast<float>(kLedRailHeight);
    const float gridW = static_cast<float>(getWidth()) - gridX;
    const float gridH = static_cast<float>(getHeight()) - gridY;
    const float colW = gridW / 16.0f;

    const auto& intervals = getScaleIntervals(cachedScale);
    const int notesPerOctave = static_cast<int>(intervals.size());
    const int totalSteps = std::max(1, notesPerOctave * std::clamp(cachedRange, 1, 3));
    const int numRows = totalSteps + 1;
    const float rowH = gridH / static_cast<float>(numRows);

    const int loStep = std::min(cachedStartStep, cachedEndStep) - 1;
    const int hiStep = std::max(cachedStartStep, cachedEndStep) - 1;

    // 1. Top LED Chaser Rail
    g.setColour(juce::Colour(0xFF16191D));
    g.fillRoundedRectangle(gridX, 0.0f, gridW, gridY - 2.0f, 3.0f);
    g.setColour(Palette::panelBorder);
    g.drawRoundedRectangle(gridX, 0.0f, gridW, gridY - 2.0f, 3.0f, 1.0f);

    for (int col = 0; col < 16; ++col)
    {
        const float cx = gridX + (static_cast<float>(col) + 0.5f) * colW;
        const bool isActive = (col == activeStepIdx);
        const bool inRange = (col >= loStep && col <= hiStep);

        ModularLookAndFeel::drawLed(g, { cx - 5.5f, 3.0f, 11.0f, 11.0f }, Palette::redLed, isActive);

        g.setColour(isActive ? Palette::amber : (inRange ? Palette::silkscreen : Palette::silkscreenDim.withAlpha(0.45f)));
        g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
        g.drawText(juce::String(col + 1).paddedLeft('0', 2),
                   static_cast<int>(cx - 14.0f), 16, 28, 13,
                   juce::Justification::centred);
    }

    // 2. Left Pitch Ruler
    g.setColour(juce::Colour(0xFF14171B));
    g.fillRoundedRectangle(0.0f, gridY, gridX - 4.0f, gridH, 3.0f);
    g.setColour(Palette::panelBorder);
    g.drawRoundedRectangle(0.0f, gridY, gridX - 4.0f, gridH, 3.0f, 1.0f);

    const int baseMidi = 60 + std::clamp(cachedRoot, 0, 11) + (cachedOctave * 12);
    const int labelStride = (rowH < 11.0f) ? 2 : 1;

    for (int d = 0; d <= totalSteps; ++d)
    {
        const int rowFromTop = totalSteps - d;
        const float ry = gridY + static_cast<float>(rowFromTop) * rowH;
        const bool isRoot = (d % notesPerOctave == 0);
        const bool isHovered = (d == hoverDegree);

        if (!isRoot && !isHovered && (d % labelStride != 0))
            continue;

        const int oct = d / notesPerOctave;
        const int idx = d % notesPerOctave;
        const int midiNote = std::clamp(baseMidi + (oct * 12) + intervals[static_cast<size_t>(idx)], 0, 127);

        g.setColour(isHovered ? juce::Colours::white
                              : (isRoot ? Palette::amber : Palette::silkscreenDim));
        g.setFont(juce::Font(juce::FontOptions(isRoot ? 10.0f : 9.0f,
                                               isRoot || isHovered ? juce::Font::bold : juce::Font::plain)));
        g.drawText(midiNoteToName(midiNote),
                   4, static_cast<int>(ry), static_cast<int>(gridX) - 10, std::max(10, static_cast<int>(rowH)),
                   juce::Justification::centredRight);
    }

    // 3. Ghielmetti Pin-Matrix Board
    const juce::Rectangle<float> matrixRect(gridX, gridY, gridW, gridH);
    g.setColour(Palette::matrixBg);
    g.fillRoundedRectangle(matrixRect, 3.0f);
    g.setColour(Palette::matrixBezel);
    g.drawRoundedRectangle(matrixRect, 3.0f, 1.6f);

    // Root-note horizontal bands
    for (int d = 0; d <= totalSteps; ++d)
    {
        if (d % notesPerOctave == 0)
        {
            const int rowFromTop = totalSteps - d;
            const float ry = gridY + static_cast<float>(rowFromTop) * rowH;
            g.setColour(Palette::amber.withAlpha(0.06f));
            g.fillRect(gridX + 1.0f, ry, gridW - 2.0f, rowH);
        }
    }

    // Column shading (active playhead, out-of-range, skipped)
    for (int col = 0; col < 16; ++col)
    {
        const float cx = gridX + static_cast<float>(col) * colW;
        const bool inRange = (col >= loStep && col <= hiStep);
        const bool skipped = (apvtsRef.getRawParameterValue(MyDreamSequencerProcessor::stepParamId(col, "skip"))->load() >= 0.5f);

        if (!inRange)
        {
            g.setColour(juce::Colours::black.withAlpha(0.38f));
            g.fillRect(cx, gridY + 1.0f, colW, gridH - 2.0f);
        }
        else if (skipped)
        {
            g.setColour(juce::Colours::black.withAlpha(0.28f));
            g.fillRect(cx, gridY + 1.0f, colW, gridH - 2.0f);
        }

        if (col == activeStepIdx)
        {
            g.setColour(Palette::redLed.withAlpha(0.11f));
            g.fillRect(cx, gridY + 1.0f, colW, gridH - 2.0f);
        }
    }

    // Horizontal & vertical silkscreen grid lines
    for (int d = 0; d <= totalSteps; ++d)
    {
        const int rowFromTop = totalSteps - d;
        const float cy = gridY + (static_cast<float>(rowFromTop) + 0.5f) * rowH;
        const bool isRoot = (d % notesPerOctave == 0);
        g.setColour(juce::Colours::white.withAlpha(isRoot ? 0.14f : 0.045f));
        g.drawLine(gridX + 1.0f, cy, gridX + gridW - 1.0f, cy, 1.0f);
    }

    for (int col = 0; col < 16; ++col)
    {
        const float cx = gridX + (static_cast<float>(col) + 0.5f) * colW;
        g.setColour(juce::Colours::white.withAlpha(0.055f));
        g.drawLine(cx, gridY + 1.0f, cx, gridY + gridH - 1.0f, 1.0f);

        if (col > 0 && (col % 4 == 0))
        {
            const float divX = gridX + static_cast<float>(col) * colW;
            g.setColour(Palette::silkscreenDim.withAlpha(0.32f));
            g.drawLine(divX, gridY + 2.0f, divX, gridY + gridH - 2.0f, 1.2f);
        }
    }

    // Matrix hole sockets
    const float socketR = std::clamp(std::min(colW, rowH) * 0.22f, 2.0f, 4.2f);
    for (int col = 0; col < 16; ++col)
    {
        const float cx = gridX + (static_cast<float>(col) + 0.5f) * colW;
        for (int row = 0; row < numRows; ++row)
        {
            const float cy = gridY + (static_cast<float>(row) + 0.5f) * rowH;
            g.setColour(juce::Colour(0xFF050608));
            g.fillEllipse(cx - socketR, cy - socketR, socketR * 2.0f, socketR * 2.0f);
            g.setColour(juce::Colours::white.withAlpha(0.08f));
            g.drawEllipse(cx - socketR, cy - socketR, socketR * 2.0f, socketR * 2.0f, 0.7f);
        }
    }

    // Hover ring
    if (hoverCol >= 0 && hoverDegree >= 0)
    {
        const int hoverRow = totalSteps - hoverDegree;
        const float hx = gridX + (static_cast<float>(hoverCol) + 0.5f) * colW;
        const float hy = gridY + (static_cast<float>(hoverRow) + 0.5f) * rowH;
        const float hr = std::clamp(std::min(colW, rowH) * 0.36f, 3.5f, 7.5f);
        g.setColour(Palette::amber.withAlpha(0.65f));
        g.drawEllipse(hx - hr, hy - hr, hr * 2.0f, hr * 2.0f, 1.2f);
    }

    // Inserted 3D Ghielmetti Pins
    const float pinR = std::clamp(std::min(colW, rowH) * 0.34f, 3.2f, 7.2f);
    for (int col = 0; col < 16; ++col)
    {
        const bool gateOn = (apvtsRef.getRawParameterValue(MyDreamSequencerProcessor::stepParamId(col, "gate"))->load() >= 0.5f);
        if (!gateOn)
            continue;

        const float pitch = apvtsRef.getRawParameterValue(MyDreamSequencerProcessor::stepParamId(col, "pitch"))->load();
        const int degree = std::clamp(static_cast<int>(std::round(pitch * static_cast<float>(totalSteps))), 0, totalSteps);
        const int row = totalSteps - degree;

        const bool acc = (apvtsRef.getRawParameterValue(MyDreamSequencerProcessor::stepParamId(col, "accent"))->load() >= 0.5f);
        const bool sld = (apvtsRef.getRawParameterValue(MyDreamSequencerProcessor::stepParamId(col, "slide"))->load() >= 0.5f);

        juce::Colour pinCol = Palette::pinIvory;
        if (acc && sld)      pinCol = Palette::pinGold;
        else if (acc)        pinCol = Palette::pinRed;
        else if (sld)        pinCol = Palette::pinCyan;

        const float px = gridX + (static_cast<float>(col) + 0.5f) * colW;
        const float py = gridY + (static_cast<float>(row) + 0.5f) * rowH;

        ModularLookAndFeel::drawGhielmettiPin(g, { px, py }, pinR, pinCol, col == activeStepIdx);
    }
}

} // namespace mds
