/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
LoopeRepoolAudioProcessorEditor::LoopeRepoolAudioProcessorEditor (LoopeRepoolAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    loopLengthForwardSlider.setSliderStyle(juce::Slider::SliderStyle::LinearVertical);
	loopLengthForwardSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
	loopLengthForwardSlider.setTextValueSuffix(" sec");
	addAndMakeVisible(loopLengthForwardSlider);
    loopLengthReverseSlider.setSliderStyle(juce::Slider::SliderStyle::LinearVertical);
	loopLengthReverseSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
	loopLengthReverseSlider.setTextValueSuffix(" sec");
	addAndMakeVisible(loopLengthReverseSlider);
    feedbackForwardSlider.setSliderStyle(juce::Slider::SliderStyle::LinearVertical);
    feedbackForwardSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
	addAndMakeVisible(feedbackForwardSlider);
	feedbackReverseSlider.setSliderStyle(juce::Slider::SliderStyle::LinearVertical);
    feedbackReverseSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
	addAndMakeVisible(feedbackReverseSlider);
    dryWetSlider.setSliderStyle(juce::Slider::SliderStyle::Rotary);
    dryWetSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
	addAndMakeVisible(dryWetSlider);
    forRevSlider.setSliderStyle(juce::Slider::SliderStyle::Rotary);
    forRevSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
	addAndMakeVisible(forRevSlider);
	recordButton.setToggleState(true, juce::dontSendNotification);
	addAndMakeVisible(recordButton);

	loopLengthForwardLabel.setText("Loop Length (Forward)", juce::dontSendNotification);
	loopLengthForwardLabel.attachToComponent(&loopLengthForwardSlider, false);
	loopLengthForwardLabel.setJustificationType(juce::Justification::centred);
	//addAndMakeVisible(loopLengthForwardLabel);
	loopLengthReverseLabel.setText("Loop Length (Reverse)", juce::dontSendNotification);
	loopLengthReverseLabel.attachToComponent(&loopLengthReverseSlider, false);
	loopLengthReverseLabel.setJustificationType(juce::Justification::centred);
	//addAndMakeVisible(loopLengthReverseLabel);
	feedbackForwardLabel.setText("Feedback (Forward)", juce::dontSendNotification);
	feedbackForwardLabel.attachToComponent(&feedbackForwardSlider, false);
	feedbackForwardLabel.setJustificationType(juce::Justification::centred);
	//addAndMakeVisible(feedbackForwardLabel);
	feedbackReverseLabel.setText("Feedback (Reverse)", juce::dontSendNotification);
	feedbackReverseLabel.attachToComponent(&feedbackReverseSlider, false);
	feedbackReverseLabel.setJustificationType(juce::Justification::centred);
	//addAndMakeVisible(feedbackReverseLabel);
	dryWetLabel.setText("Dry/Wet", juce::dontSendNotification);
	dryWetLabel.attachToComponent(&dryWetSlider, false);
	dryWetLabel.setJustificationType(juce::Justification::centred);
	//addAndMakeVisible(dryWetLabel);
	forRevLabel.setText("Forward/Reverse", juce::dontSendNotification);
	forRevLabel.attachToComponent(&forRevSlider, false);
	forRevLabel.setJustificationType(juce::Justification::centred);
	//addAndMakeVisible(forRevLabel);
	recordButtonLabel.setText("Record", juce::dontSendNotification);
	recordButtonLabel.attachToComponent(&recordButton, false);
	recordButtonLabel.setJustificationType(juce::Justification::centredLeft);
	//addAndMakeVisible(recordButtonLabel);

	loopLengthForwardAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "forLoopLength", loopLengthForwardSlider);
	loopLengthReverseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "backLoopLength", loopLengthReverseSlider);
	feedbackForwardAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "forFeedback", feedbackForwardSlider);
	feedbackReverseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "backFeedback", feedbackReverseSlider);
	dryWetAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "dryWet", dryWetSlider);
	forRevAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "forRev", forRevSlider);
	recordButtonAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "record", recordButton);

    setSize (800, 300);
}

LoopeRepoolAudioProcessorEditor::~LoopeRepoolAudioProcessorEditor()
{
}

//==============================================================================
void LoopeRepoolAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}


void LoopeRepoolAudioProcessorEditor::resized()
{
	// Reserve extra space at the bottom for attached labels
	auto bounds = getLocalBounds().reduced(10);
	bounds = bounds.removeFromBottom(250);
	const int labelPadding = 25;

	const int colWidth = bounds.getWidth() / 9;

	// Helper lambda: shrinks the area slightly from the bottom so the attached label fits
	auto setSliderBounds = [labelPadding](juce::Rectangle<int> area, juce::Component& comp)
		{
			area.removeFromBottom(labelPadding); // Leave space at bottom for label
			comp.setBounds(area);
		};

	setSliderBounds(bounds.removeFromLeft(colWidth), loopLengthForwardSlider);
	setSliderBounds(bounds.removeFromLeft(colWidth), loopLengthReverseSlider);
	setSliderBounds(bounds.removeFromLeft(colWidth * 2), forRevSlider);
	setSliderBounds(bounds.removeFromLeft(colWidth), feedbackForwardSlider);
	setSliderBounds(bounds.removeFromLeft(colWidth), feedbackReverseSlider);
	setSliderBounds(bounds.removeFromLeft(colWidth * 2), dryWetSlider);

	bounds.removeFromBottom(labelPadding);
	bounds.removeFromLeft(30);
	recordButton.setBounds(bounds);
}
