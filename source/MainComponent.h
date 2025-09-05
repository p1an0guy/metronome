// MainComponent.h
#pragma once
#include "AudioEngine.h"
#include "LinkEngine.h"
#include <JuceHeader.h>

class MainComponent : public juce::Component, private juce::Timer {
public:
  MainComponent();
  ~MainComponent() override = default;

  void paint(juce::Graphics &) override;
  void resized() override;

private:
  void timerCallback() override { repaint(); }
  static juce::String hhmmss(double s);

  LinkEngine link{120.0, 4};
  std::unique_ptr<AudioEngine> audio; // optional
  double startTime = 0.0;
  double elapsedWhenStopped = 0.0;
  bool elapsedRunning = false;
  juce::ToggleButton stayOnTopToggle{"Stay on Top"};
  juce::Rectangle<int> elapsedTimeBounds; // clickable area for elapsed time

  juce::Label quantumLabel{"QuantumLabel", "Beats per bar:"};
  juce::TextEditor quantumInput;
  void updateQuantumFromInput();

  void mouseUp(const juce::MouseEvent &event) override;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
