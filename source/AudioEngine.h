// AudioEngine.h
#pragma once
#include "LinkEngine.h"
#include <JuceHeader.h>

class AudioEngine : public juce::AudioIODeviceCallback {
public:
  explicit AudioEngine(LinkEngine &link) : linkRef(link) {
    deviceManager.initialise(0, 2, nullptr, true);
    deviceManager.addAudioCallback(this);
  }
  ~AudioEngine();

  void audioDeviceIOCallback(const float ** /*in*/, int /*numIn*/, float **out, int numOut, int numFrames);
  void audioDeviceAboutToStart(juce::AudioIODevice *dev) override;
  void audioDeviceStopped() override;

private:
  juce::AudioDeviceManager deviceManager;
  LinkEngine &linkRef;
  double sampleRate{44100.0};
};
