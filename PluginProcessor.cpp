#include "PluginProcessor.h"
 #include "PluginEditor.h"
 
 using namespace juce;
 
 //==============================================================================
 
 AcidSequencerAudioProcessor::AcidSequencerAudioProcessor()
 // #ifndef JucePlugin_PreferredChannelConfigurations
 // : AudioProcessor (BusesProperties()
 // #if ! JucePlugin_IsMidiEffect
 // #if ! JucePlugin_IsSynth
 // .withInput ("Input", juce::AudioChannelSet::stereo(), true)
 // #endif
 // .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
 // #endif
 // )
 // #else
 : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
 // #endif
, apvts(*this, nullptr, "PARAMETERS", createParameters())
{
    for (int i = 0; i < 8; ++i)
    {
        stepPitchParams[i] = apvts.getRawParameterValue("stepPitch" + std::to_string(i));
        stepVolumeParams[i] = apvts.getRawParameterValue("stepVolume" + std::to_string(i));
        stepOnParams[i] = apvts.getRawParameterValue("stepOn" + std::to_string(i));
        cutoffParams[i] = apvts.getRawParameterValue("cutoff" + std::to_string(i));
        resonanceParams[i] = apvts.getRawParameterValue("resonance" + std::to_string(i));
        portamentoParams[i] = apvts.getRawParameterValue("portamento" + std::to_string(i));
        distortionParams[i] = apvts.getRawParameterValue("distortion" + std::to_string(i));
    }
}
 
 AcidSequencerAudioProcessor::~AcidSequencerAudioProcessor()
 {
 }
 
 //==============================================================================
 
 const juce::String AcidSequencerAudioProcessor::getName() const
 {
 return JucePlugin_Name;
 }
 
 bool AcidSequencerAudioProcessor::acceptsMidi() const
 {
 #if JucePlugin_WantsMidiInput
 return true;
 #else
 return false;
 #endif
 }
 
 bool AcidSequencerAudioProcessor::producesMidi() const
 {
 #if JucePlugin_ProducesMidiOutput
 return true;
 #else
 return false;
 #endif
 }
 
 bool AcidSequencerAudioProcessor::isMidiEffect() const
 {
 #if JucePlugin_IsMidiEffect
 return true;
 #else
 return false;
 #endif
 }
 
 double AcidSequencerAudioProcessor::getTailLengthSeconds() const
 {
 return 0.0;
 }
 
 int AcidSequencerAudioProcessor::getNumPrograms()
 {
 return 1;
 }
 
 int AcidSequencerAudioProcessor::getCurrentProgram()
 {
 return 0;
 }
 
 void AcidSequencerAudioProcessor::setCurrentProgram (int index)
 {
 juce::ignoreUnused(index);
 }
 
 const juce::String AcidSequencerAudioProcessor::getProgramName (int index)
 {
 juce::ignoreUnused(index);
 return {};
 }
 
 void AcidSequencerAudioProcessor::changeProgramName (int index, const juce::String& newName)
 {
 juce::ignoreUnused(index, newName);
 }
 
 //==============================================================================
 
 void AcidSequencerAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
     juce::ignoreUnused (samplesPerBlock);
     
     //SamplesPerStep from tempo
     
     /* This section will work towards the later stages when testing moves into a DAW. For now, the standlaone is hardcoded into 120 for testing purposes. */
     
//     double bpm = *apvts.getRawParameterValue("rate");
//     double beatsPerSecond = bpm / 60.0;
//     double stepsPerSecond = beatsPerSecond * 4.0; // 4 steps per beat (16th notes)
//     samplesPerStep = sampleRate / stepsPerSecond;
//     sampleCounter = 0.0;
     
     //Reinitalise (avoids click on start-up)
     currentSampleRate = (float) sampleRate;
     phasePos = 0.0;
     sampleCounter = samplesPerStep;
     smoothedPlay = 0.0f;
     smoothedGain = 0.0f;
     gain = 0.0f;
     currentFrequency = 0.0f;
     targetFrequency = 0.0f;
     
     //Cutoff
     currentCutoff = 1000.0f;
     targetCutoff = 1000.0f;
     
     //Reverb
     reverbParams.roomSize = 0.5f;
     reverbParams.damping = 0.5f;
     reverbParams.wetLevel = 0.0f;
     reverbParams.dryLevel = 1.0f;
     reverbParams.width = 1.0f;
     
     reverb.setParameters(reverbParams);
     
     //Delay
     juce::dsp::ProcessSpec spec;
     spec.sampleRate = currentSampleRate;
     spec.maximumBlockSize = getBlockSize();
     spec.numChannels = 1;

     delayLine.setMaximumDelayInSamples((int)(2.0 * sampleRate));
     delayLine.prepare(spec);
     delayLine.reset();
 }
     
     void AcidSequencerAudioProcessor::releaseResources()
     {
         
     }
     
#ifndef JucePlugin_PreferredChannelConfigurations
     bool AcidSequencerAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
     {
#if JucePlugin_IsMidiEffect
         juce::ignoreUnused (layouts);
         return true;
#else
         if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
             && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
             return false;
         
#if ! JucePlugin_IsSynth
         if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
             return false;
#endif
         
         return true;
#endif
     }
#endif
     
     //==============================================================================
     juce::AudioProcessorValueTreeState::ParameterLayout AcidSequencerAudioProcessor::createParameters()
     {
         std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
         
         constexpr int VERSION = 1;
         
         // Row 1: Waveform and Rate
         
         params.push_back(std::make_unique<juce::AudioParameterChoice>(
                                                                       ParameterID("waveform", VERSION), "Waveform", juce::StringArray("Sine", "Square", "Saw"), 0));
         
         params.push_back(std::make_unique<juce::AudioParameterFloat>(
                                                                      ParameterID("rate", VERSION), "Rate", 80.0f, 240.0f, 140.0f));
         
         // Row 2: FX
         
         for (int i = 0; i < 8; ++i)
         {
             params.push_back(std::make_unique<juce::AudioParameterFloat>(
                                                                          ParameterID("cutoff" + std::to_string(i), VERSION),"Cutoff" + std::to_string(i + 1), 200, 20000, 200));
         }
         
         for (int i = 0; i < 8; ++i)
         {
             params.push_back(std::make_unique<juce::AudioParameterFloat>(
                                                                          ParameterID("resonance" + std::to_string(i), VERSION),"Resonance" + std::to_string(i + 1), 0.1, 1.0, 0.1));
         }
         
         for (int i = 0; i < 8; ++i)
         {
             params.push_back(std::make_unique<juce::AudioParameterFloat>(
                                                                          ParameterID("portamento" + std::to_string(i), VERSION),"Portamento" + std::to_string(i + 1), 0.0, 1.0, 0.0));
         }
         
         for (int i = 0; i < 8; ++i)
         {
             params.push_back(std::make_unique<juce::AudioParameterFloat>(
                                                                          ParameterID("distortion" + std::to_string(i), VERSION),"Distortion" + std::to_string(i + 1), 0.1, 1.0, 0.1));
         }
         
         // Row 3: ADSR and others
         
         params.push_back(std::make_unique<juce::AudioParameterFloat>(
                                                                      ParameterID("attack", VERSION), "Attack", 0.1f, 1.0f, 0.1f));
         
         params.push_back(std::make_unique<juce::AudioParameterFloat>(
                                                                      ParameterID("decay", VERSION), "Decay", 0.0f, 1.0f, 0.0f));
         
         params.push_back(std::make_unique<juce::AudioParameterFloat>(
                                                                      ParameterID("sustain", VERSION), "Sustain", 0.0f, 1.0f, 0.0f));
         
         params.push_back(std::make_unique<juce::AudioParameterFloat>(
                                                                      ParameterID("release", VERSION), "Release", 0.0f, 1.0f, 0.0f));
         
         params.push_back(std::make_unique<juce::AudioParameterFloat>(
                                                                      ParameterID("transpose", VERSION), "Transpose", -24, 36, 0));
         
         params.push_back(std::make_unique<juce::AudioParameterFloat>(
                                                                      ParameterID("delay", VERSION), "Delay", 0.0f, 1.0f, 0.0f));
         
         params.push_back(std::make_unique<juce::AudioParameterFloat>(
                                                                      ParameterID("reverb", VERSION), "Reverb", 0.0f, 1.0f, 0.0f));
         
         // Row 4: System features
         
         for (int i = 0; i < 8; ++i)
         {
             params.push_back(std::make_unique<juce::AudioParameterFloat>(
                                                                          ParameterID("stepVolume" + std::to_string(i), VERSION),"Step Volume " + std::to_string(i + 1), 0.0f, 1.0f, 1.0f));
         }
         
         for (int i = 0; i < 8; ++i)
         {
             params.push_back(std::make_unique<juce::AudioParameterFloat>(
                                                                          ParameterID("stepPitch" + std::to_string(i), VERSION), "Step Pitch " + std::to_string(i + 1), 48.0f, 72.0f, 55.0f));
         }
         
         params.push_back(std::make_unique<juce::AudioParameterBool>(
                                                                     ParameterID("clear", VERSION), "Clear", false));
         
         params.push_back(std::make_unique<juce::AudioParameterBool>(
                                                                     ParameterID("startstop", VERSION), "Start/Stop", true));
         
         params.push_back(std::make_unique<juce::AudioParameterBool>(
                                                                     ParameterID("randomiser", VERSION), "Randomiser", false));
         
         params.push_back(std::make_unique<juce::AudioParameterBool>(
                                                                     ParameterID("save", VERSION), "Save", false));
         
         params.push_back(std::make_unique<juce::AudioParameterFloat>(
                                                                      ParameterID("masterVolume", VERSION), "Master Volume", 0.0f, 1.0f, 0.5f));
         
         // Step logic:
         
         for (int i = 0; i < 8; ++i)
         {
             params.push_back(std::make_unique<juce::AudioParameterBool>(
                                                                         ParameterID("stepOn" + std::to_string(i), VERSION), "Step " + std::to_string(i) + " On", true ));
         }
         
         return { params.begin(), params.end() };
     }
     
     //==============================================================================
     void AcidSequencerAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
     {
         juce::ScopedNoDenormals noDenormals;
         juce::ignoreUnused(midiMessages);
         
         auto numChannels = buffer.getNumChannels();
         auto numSamples = buffer.getNumSamples();
         
         constexpr double twoPi = 2.0 * juce::MathConstants<double>::pi;
         
         const double tempo = 120; // Hardcoded tempo (temporary- will change to DAW controlled tempo)
         samplesPerStep = (60.0 / tempo) * currentSampleRate;
         
         //Read parameters
         int waveValue = *apvts.getRawParameterValue("waveform");
         float masterVolume = *apvts.getRawParameterValue("masterVolume");
         bool startstopParam = *apvts.getRawParameterValue("startstop");
         int transpose = (int)*apvts.getRawParameterValue("transpose");
         float delayParam = *apvts.getRawParameterValue("delay");
         float reverbAmount = *apvts.getRawParameterValue("reverb");
         
         float playTarget = startstopParam ? 1.0f : 0.0f;
         
         //Waveform smoothing
         if (waveValue != lastWaveValue)
         {
             fadeCounter = 64;
             lastWaveValue = waveValue;
         }
         
         for (int i = 0; i < numSamples; ++i)
         {
             float sample = 0.0f;
             float sine = std::sin(phasePos);
             
             if (waveValue == 0) // Sine wave
             {
                 sample = sine * 0.30f;
             }
             else if (waveValue == 1) // Square wave (with shaping)
             {
                 sample = std::tanh(sine * 5.0f) * 0.25f;
             }
             else if (waveValue == 2) // Saw wave (with shaping)
             {
                 float normPhase = phasePos / (2.0f * juce::MathConstants<float>::pi);
                 float tri = 2.0f * std::abs(2.0f * normPhase - 1.0f) - 1.0f;
                 float rawSaw = (2.0f * normPhase - 1.0f);
                 sample = 0.7f * tri + 0.3f * rawSaw;
                 sample = std::tanh(sample * 1.2f) * 0.5f;
             }
             
             if (fadeCounter > 0) //Waveform smoothing continued
             {
                 float fade = 1.0f - (float(fadeCounter) / 64.0f);
                 sample *= fade;
                 fadeCounter--;
             }
             
             smoothedPlay += 0.01f * (playTarget - smoothedPlay); //Start/stop smoothing continued
             sample *= smoothedPlay;
             
             smoothedGain += 0.002f * (gain - smoothedGain); //Gain smoothing
             sample *= smoothedGain;
             
             //Distortion
             currentDistortion += 0.01f * (targetDistortion - currentDistortion);
             distortionDrive = 1.0f + currentDistortion * 4.0f;
             
             float x = sample * distortionDrive;
             sample = x - (x * x * x) / 3.0f; //Cubing for saturated distortion
             sample *= 0.3f; //Remove 0.3 for more bite
             
             sample = std::tanh(sample); //Soft limiter
             
             // Smoothing
             currentCutoff += 0.01f * (targetCutoff - currentCutoff);
             currentResonance += 0.01f * (targetResonance - currentResonance);
             
             // Cutoff (-12dB)
             /* -12 dB low pass filter cutoff (pole1 + pole2), as seen in standard 303s */
             float warpedCutoff = std::pow(currentCutoff / 20000.0f, 0.3f) * 20000.0f;
             warpedCutoff *= (1.0f - 0.4f * currentResonance);
             float cutoff = 1.0f - std::exp(-2.0f * juce::MathConstants<float>::pi * warpedCutoff / currentSampleRate);
             
             //Resonance
             /* Infinite impulse response resonance for cutoff saturation and acid effect */
             float resonanceDrive = 1.0f + currentResonance * 1.2f;
             sample *= resonanceDrive;
             
             float res = currentResonance;
             float resFeedback = res * res * 2.0f;
             float filterInput = sample - resFeedback * (pole2 - pole1);
             float shaped = std::tanh(filterInput * 1.5f);
             filterInput = shaped + 0.2f * (shaped * shaped * shaped);
             
             // Apply -12dB LPF with resonance
             pole1 += cutoff * (filterInput - pole1);
             pole2 += cutoff * (pole1 - pole2);
             sample = pole2;
             
             //Portamento smoothing
             currentFrequency += portamentoSmoothing * (targetFrequency - currentFrequency);
             
             //Phase increment using (smoothed) portamento frequency
             if (currentFrequency > 0.0f)
             {
                 float transposedFrequency = currentFrequency * std::pow(2.0f, transpose / 12.0f); // Transpose in semitones
                 phaseInc = transposedFrequency * twoPi / currentSampleRate;
             }
             else
             {
                 phaseInc = 0.0f; // prevent silence
             }
             
             // Phase position and increment
             phasePos += phaseInc;
             if (phasePos >= twoPi)
                 phasePos -= twoPi;
             
             // Sequencer Logic
             sampleCounter++;
             if (sampleCounter >= samplesPerStep)
             {
                 float pitch = *stepPitchParams[currentStep];
                 float volume = *stepVolumeParams[currentStep];
                 bool stepOn = (*stepOnParams[currentStep] > 0.5f);
                 float portamento = *portamentoParams[currentStep];
                 
                 if (stepOn)
                 {
                     //Transposition
                     /* 5 Octaves transposition range, as seen with a standard 303 */
                     float transposedPitch = pitch + transpose;
                     transposedPitch = juce::jlimit(0.0f, 127.0f, transposedPitch);
                     
                     //Portamento (legato)
                     float newFrequency = juce::MidiMessage::getMidiNoteInHertz((int)transposedPitch);
                     
                     float glideTime = 0.001f + portamento * 0.2f;
                     portamentoSmoothing = 1.0f - std::exp(-1.0f / (glideTime * currentSampleRate));
                     
                     if (portamento > 0.01f)
                     {
                         targetFrequency = newFrequency;
                     }
                     else
                     {
                         currentFrequency = newFrequency;
                         targetFrequency = newFrequency;
                     }
                     
                     currentPitch = transposedPitch;
                     gain = volume;
                     
                     //Read effects
                     targetCutoff = *cutoffParams[currentStep];
                     targetResonance = *resonanceParams[currentStep];
                     targetDistortion = *distortionParams[currentStep];
                     
                 }
                 else
                 {
                     gain = 0.0;
                 }
                 
                 sampleCounter = 0;
                 currentStep++;
                 if (currentStep == 8)
                     currentStep = 0;
             }
             
             //Delay
             delayTimeSmoothed += 0.001f * (delayParam - delayTimeSmoothed); //Smoothing
             delayFeedbackSmoothed = delayTimeSmoothed * delayTimeSmoothed;
             delayMixSmoothed = delayTimeSmoothed;
             
             // Tempo-synced delay
             float delaySamples = samplesPerStep * (0.25f + 0.75f * delayTimeSmoothed);
             float delayed = delayLine.popSample(0, delaySamples);

             // Tape character
             delayed = std::tanh(delayed * 1.2f);
             tapeLP += 0.1f * (delayed - tapeLP);
             delayed = tapeLP;

             delayLine.pushSample(0, sample + delayed * delayFeedbackSmoothed);
             sample += (delayed - sample) * delayMixSmoothed;
             
             //Limiter & Master volume
             sample = std::tanh(sample * 1.2f);
             sample *= masterVolume;
             
             for (int ch = 0; ch < numChannels; ++ch)
             {
                 buffer.setSample(ch, i, sample);
             }
         }
         
         //Reverb
         reverbParams.wetLevel = reverbAmount;
         reverbParams.dryLevel = 1.0f;
         reverb.setParameters(reverbParams);
         
         juce::dsp::AudioBlock<float> block(buffer);
         juce::dsp::ProcessContextReplacing<float> context(block);
         reverb.process(context);
     }

     //==============================================================================
     void AcidSequencerAudioProcessor::clearSequence()
     {
         
     }
     
     void AcidSequencerAudioProcessor::randomiseSequence()
     {
         
     }
     
     void AcidSequencerAudioProcessor::saveSequence()
     {
         
     }
     
     //==============================================================================
     
     bool AcidSequencerAudioProcessor::hasEditor() const
     {
         return true;
     }
     
     juce::AudioProcessorEditor* AcidSequencerAudioProcessor::createEditor()
     {
         return new AcidSequencerAudioProcessorEditor (*this);
     }
     
     //==============================================================================
     
     void AcidSequencerAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
     {
         juce::ignoreUnused(destData);
     }
     
     void AcidSequencerAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
     {
         juce::ignoreUnused(data, sizeInBytes);
     }
     
     //==============================================================================
     
     juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
     {
         return new AcidSequencerAudioProcessor();
     }
