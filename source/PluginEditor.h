/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

// #include <JuceHeader.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

//==============================================================================
/**
*/
class LoopeRepoolAudioProcessorEditor  : public juce::AudioProcessorEditor
{
public:
    LoopeRepoolAudioProcessorEditor (LoopeRepoolAudioProcessor&);
    ~LoopeRepoolAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    LoopeRepoolAudioProcessor& audioProcessor;

	juce::Slider loopLengthForwardSlider;
	juce::Slider loopLengthReverseSlider;
	juce::Slider feedbackForwardSlider;
	juce::Slider feedbackReverseSlider;
	juce::Slider dryWetSlider;
	juce::Slider forRevSlider;
	juce::ToggleButton recordButton;

	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> loopLengthForwardAttachment;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> loopLengthReverseAttachment;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> feedbackForwardAttachment;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> feedbackReverseAttachment;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> dryWetAttachment;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> forRevAttachment;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> recordButtonAttachment;

	juce::Label loopLengthForwardLabel;
	juce::Label loopLengthReverseLabel;
	juce::Label feedbackForwardLabel;
	juce::Label feedbackReverseLabel;
	juce::Label dryWetLabel;
	juce::Label forRevLabel;
	juce::Label recordButtonLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LoopeRepoolAudioProcessorEditor)
};

using PluginEditor = LoopeRepoolAudioProcessorEditor;
