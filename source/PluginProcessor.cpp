/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
LoopeRepoolAudioProcessor::LoopeRepoolAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       )
	, apvts(*this, nullptr, "Parameters", createParameterLayout())
#endif
{
}

LoopeRepoolAudioProcessor::~LoopeRepoolAudioProcessor()
{
}

juce::AudioProcessorValueTreeState::ParameterLayout LoopeRepoolAudioProcessor::createParameterLayout()
{
	std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
	params.push_back(std::make_unique<juce::AudioParameterFloat> ("forLoopLength", "Length Forward", 1.0f, 10.0f, 2.0f));
	params.push_back(std::make_unique<juce::AudioParameterFloat> ("backLoopLength", "Length Rev", 1.0f, 10.0f, 3.0f));
	params.push_back(std::make_unique<juce::AudioParameterFloat> ("forFeedback", "Feedback Forward", 0.0f, 1.0f, 0.5f));
	params.push_back(std::make_unique<juce::AudioParameterFloat> ("backFeedback", "Feedback Rev", 0.0f, 1.0f, 0.5f));
	params.push_back(std::make_unique<juce::AudioParameterFloat> ("dryWet", "Dry/Wet", 0.0f, 1.0f, 0.5f));
	params.push_back(std::make_unique<juce::AudioParameterFloat> ("forRev", "Forward/Reverse", 0.0f, 1.0f, 0.5f));
	params.push_back(std::make_unique<juce::AudioParameterBool>  ("record", "Record", true));
	return { params.begin(), params.end() };
}

//==============================================================================
const juce::String LoopeRepoolAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool LoopeRepoolAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool LoopeRepoolAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool LoopeRepoolAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double LoopeRepoolAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int LoopeRepoolAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int LoopeRepoolAudioProcessor::getCurrentProgram()
{
    return 0;
}

void LoopeRepoolAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String LoopeRepoolAudioProcessor::getProgramName (int index)
{
    return {};
}

void LoopeRepoolAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================
void LoopeRepoolAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
	int max_duration = 10;
    bufferLength = sampleRate * max_duration;
	forwardBuffer.setSize (getTotalNumInputChannels(), bufferLength);
	forwardBuffer.clear();
	reverseBuffer.setSize(getTotalNumInputChannels(), bufferLength);
    reverseBuffer.clear();
	SemiReverseBuffer.setSize(getTotalNumInputChannels(), bufferLength);
    SemiReverseBuffer.clear();

    const float forLoopLength = *apvts.getRawParameterValue("forLoopLength");
    const float backLoopLength = *apvts.getRawParameterValue("backLoopLength");
    const int current_buffer_length_forward = (int)(sampleRate * forLoopLength);
    const int current_buffer_length_reverse = (int)(sampleRate * backLoopLength);

	writePointerF = 0;
	writePointerR = current_buffer_length_reverse - 1;
	writePointerRR = 0;
    readPointerF = (int)(current_buffer_length_forward * 0.5f);
    readPointerR = 0;
    readPointerRR = 0;
}

void LoopeRepoolAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool LoopeRepoolAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

void LoopeRepoolAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

	const float forFeedback = *apvts.getRawParameterValue("forFeedback");
	const float backFeedback = *apvts.getRawParameterValue("backFeedback");
	const float dryWet = *apvts.getRawParameterValue("dryWet");
    const float forRev = *apvts.getRawParameterValue("forRev");
    const auto sampleRate = getSampleRate();

    const float forLoopLength = *apvts.getRawParameterValue("forLoopLength");
    const float backLoopLength = *apvts.getRawParameterValue("backLoopLength");
	const int current_buffer_length_forward = (int)(sampleRate * forLoopLength);
	const int current_buffer_length_reverse = (int)(sampleRate * backLoopLength);

    const bool isRecording = *apvts.getRawParameterValue("record") > 0.5f;

	for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
		for (int channel = 0; channel < totalNumInputChannels; ++channel)
		{
			const float in = buffer.getReadPointer(channel)[sample];
			const float delayedSampleF = forwardBuffer.getReadPointer(channel)[readPointerF];
			const float delayedSampleR = reverseBuffer.getReadPointer(channel)[readPointerR];
			const float delayedSampleRR = SemiReverseBuffer.getReadPointer(channel)[readPointerRR];
            const float recIn = isRecording ? in : 0.0f;
            forwardBuffer.getWritePointer(channel)[writePointerF] = recIn + (delayedSampleF * forFeedback);
            reverseBuffer.getWritePointer(channel)[writePointerR] = recIn + (delayedSampleRR * backFeedback);
            SemiReverseBuffer.getWritePointer(channel)[writePointerRR] = recIn + (delayedSampleRR * backFeedback);
            const float loopSample = ((1.0f - forRev) * delayedSampleF) + (forRev * delayedSampleR);
            buffer.getWritePointer(channel)[sample] = (in * (1.0f - dryWet)) + (loopSample * dryWet);
		}

		writePointerF++;
		readPointerF++;
		writePointerR--;
		readPointerR++;
		writePointerRR++;
		readPointerRR++;

		if (writePointerF >= current_buffer_length_forward)
			writePointerF = 0;
		if (readPointerF >= current_buffer_length_forward)
			readPointerF = 0;
		if (writePointerR < 0 || writePointerR >= current_buffer_length_reverse)
			writePointerR = current_buffer_length_reverse - 1;
		if (readPointerR >= current_buffer_length_reverse)
			readPointerR = 0;
		if (writePointerRR >= current_buffer_length_reverse)
			writePointerRR = 0;
		if (readPointerRR >= current_buffer_length_reverse)
			readPointerRR = 0;
    }
}

//==============================================================================
bool LoopeRepoolAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* LoopeRepoolAudioProcessor::createEditor()
{
    return new LoopeRepoolAudioProcessorEditor (*this);
}

//==============================================================================
void LoopeRepoolAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void LoopeRepoolAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LoopeRepoolAudioProcessor();
}
