#pragma once
#include <JuceHeader.h>

class WaekyuciLookAndFeel : public juce::LookAndFeel_V4 {
public:
    WaekyuciLookAndFeel() {
        setColour(juce::ResizableWindow::backgroundColourId,  juce::Colour(0xFF1A1A2E));
        setColour(juce::TextButton::buttonColourId,           juce::Colour(0xFF0F3460));
        setColour(juce::TextButton::buttonOnColourId,         juce::Colour(0xFFE94560));
        setColour(juce::TextButton::textColourOffId,          juce::Colour(0xFFEAEAEA));
        setColour(juce::TextButton::textColourOnId,           juce::Colour(0xFFEAEAEA));
        setColour(juce::TextEditor::backgroundColourId,       juce::Colour(0xFF16213E));
        setColour(juce::TextEditor::textColourId,             juce::Colour(0xFFEAEAEA));
        setColour(juce::TextEditor::outlineColourId,          juce::Colour(0xFF0F3460));
        setColour(juce::TextEditor::focusedOutlineColourId,   juce::Colour(0xFFE94560));
        setColour(juce::ComboBox::backgroundColourId,         juce::Colour(0xFF16213E));
        setColour(juce::ComboBox::textColourId,               juce::Colour(0xFFEAEAEA));
        setColour(juce::ComboBox::outlineColourId,            juce::Colour(0xFF0F3460));
        setColour(juce::ComboBox::arrowColourId,              juce::Colour(0xFF888888));
        setColour(juce::PopupMenu::backgroundColourId,        juce::Colour(0xFF16213E));
        setColour(juce::PopupMenu::textColourId,              juce::Colour(0xFFEAEAEA));
        setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xFF0F3460));
        setColour(juce::Label::textColourId,                  juce::Colour(0xFF888888));
        setColour(juce::ScrollBar::thumbColourId,             juce::Colour(0xFF0F3460));
        setColour(juce::ProgressBar::backgroundColourId,      juce::Colour(0xFF16213E));
        setColour(juce::ProgressBar::foregroundColourId,      juce::Colour(0xFFE94560));
    }

    juce::Font getTextButtonFont(juce::TextButton&, int) override {
        return juce::Font("Inter", 13.0f, juce::Font::plain);
    }

    juce::Font getLabelFont(juce::Label&) override {
        return juce::Font("Inter", 11.0f, juce::Font::plain);
    }

    juce::Font getComboBoxFont(juce::ComboBox&) override {
        return juce::Font("Inter", 13.0f, juce::Font::plain);
    }
};
