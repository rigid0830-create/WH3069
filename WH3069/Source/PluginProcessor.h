#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Dsp.h"
class WH3069Processor : public juce::AudioProcessor,
                        private juce::AudioProcessorValueTreeState::Listener {
public:
  WH3069Processor();
  ~WH3069Processor() override;
  void prepareToPlay(double,int) override;
  void releaseResources() override {}
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }
  const juce::String getName() const override { return "WH3069"; }
  bool acceptsMidi() const override { return false; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 0; }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int,const juce::String&) override {}
  void getStateInformation(juce::MemoryBlock& d) override;
  void setStateInformation(const void*,int) override;
  bool isBusesLayoutSupported(const BusesLayout&) const override;
  void syncStereoLink() { syncLinkedParameters(0); } // ch2 := ch1 (preset load)
  juce::AudioProcessorValueTreeState apvts;
  std::atomic<float> gr1{0}, gr2{0};
  static juce::AudioProcessorValueTreeState::ParameterLayout layout();
private:
  void parameterChanged(const juce::String& parameterID, float newValue) override;
  void syncLinkedParameters(int sourceChannel); // 0 = ch1 -> ch2, 1 = ch2 -> ch1
  std::atomic<bool> syncingLink{false};
  wh3069::Channel comp[2]; wh3069::Limiter lim[2]; double rms[2]={0,0};
  // Slow-attack sidechain high-pass state (reference spec: 6 dB/oct below
  // 100 Hz desensitisation) and its RMS, per channel.
  double rmsHp[2]={0,0}, hpX[2]={0,0}, hpY[2]={0,0}, sampleRate=48000;
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WH3069Processor)
};
