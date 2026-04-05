/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>


//==============================================================================
/**
*/
class AcidSequencerAudioProcessor  : public juce::AudioProcessor
{
public:
    
public:
    //==============================================================================
    juce::AudioProcessorValueTreeState apvts;
    juce::AudioProcessorValueTreeState::ParameterLayout createParameters();
    //==============================================================================
    AcidSequencerAudioProcessor();
    ~AcidSequencerAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    
private:
    //===============================================================================
    
        //Sample rate and Fade counter
        float currentSampleRate = 44100.0f;
        int fadeCounter = 0.0;
    
        //Step button features
        void clearSequence();
        void randomiseSequence();
        void saveSequence ();
        void startstopSequence ();

        //FX
        std::atomic<float>* stepPitchParams[8];
        std::atomic<float>* stepVolumeParams[8];
        std::atomic<float>* stepOnParams[8];
        std::atomic<float>* cutoffParams[8];
        std::atomic<float>* resonanceParams[8];
        std::atomic<float>* portamentoParams[8];
        std::atomic<float>* distortionParams[8];

        //
        float attack;
        float decay;
        float sustain;
        float release;
    
        //Cutoff (-12dB)
        float pole1 = 0.0f;
        float pole2 = 0.0f;
        float currentCutoff = 1000.0f;
        float targetCutoff = 1000.0f;
    
        //Resonance (IIR)
        float currentResonance = 0.1f;
        float targetResonance  = 0.1f;
    
        //Portamento
        float currentFrequency = 0.0f;
        float targetFrequency = 0.0f;
        float portamentoSmoothing = 0.0f;
 
        //Transposition
        float currentPitch = 60.0f; // initalise to middle C
        
        //Distortion
        float currentDistortion;
        float targetDistortion;
        float distortionDrive;
    
        //Reverb
        juce::dsp::Reverb reverb;
        juce::dsp::Reverb::Parameters reverbParams;
    
        //Delay
        juce::dsp::DelayLine<float> delayLine { 48000 };
        float delayTime;
        float delayFeedback;
        float delayMix;
        float tapeLP = 0.0f;
    
        //Smoothing
        int lastWaveValue = 0.0;
        float smoothedGain = 0.0f;
        float smoothedPlay = 0.0f;
        float gain = 0.0f;
        float delayTimeSmoothed = 0.0f;
        float delayFeedbackSmoothed = 0.0f;
        float delayMixSmoothed = 0.0f;
        
        // Step ON/OFF switches
        bool stepOn[8];
        bool isPlaying = false;
        int currentScale = 0.0;
    
        //Sequencer clock
        int currentStep = 0.0;
        double samplesPerStep = 0.0;
        double sampleCounter = 0.0;

        // Current tone
        double phasePos = 0.0;
        double phaseInc = 0.0;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AcidSequencerAudioProcessor)
    };
