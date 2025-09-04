#include "MainComponent.h"

MainComponent::MainComponent() {
  setOpaque(true);
  setSize(800, 420);
  startTime = juce::Time::getMillisecondCounterHiRes();
  elapsedWhenStopped = 0.0;
  elapsedRunning = false;
  addAndMakeVisible(stayOnTopToggle);
  stayOnTopToggle.setToggleState(false, juce::dontSendNotification);
  stayOnTopToggle.onClick = [this]() {
    if (auto *topLevel = getTopLevelComponent()) {
      topLevel->setAlwaysOnTop(stayOnTopToggle.getToggleState());
    }
  };
  startTimerHz(60);
}

void MainComponent::paint(juce::Graphics &g) {
  g.fillAll(juce::Colours::black);
  g.setColour(juce::Colours::white);

  // Get Link snapshot
  const auto &snap = link.get();
  double beat = snap.beatTime.load();
  int q = snap.quantum.load();
  double tempo = snap.tempo.load();

  // Calculate beat in bar (quarter note)
  int bars = static_cast<int>(std::floor(beat / q));
  double inBar = beat - bars * q;
  int beatInBar = static_cast<int>(std::floor(inBar)) + 1;

  // Elapsed time logic (user-controlled)
  double now = juce::Time::getMillisecondCounterHiRes();
  double elapsed = 0.0;
  if (elapsedRunning) {
    elapsed = (now - startTime) + elapsedWhenStopped;
  } else {
    elapsed = elapsedWhenStopped;
  }
  elapsed /= 1000.0; // ms to seconds

  // Draw BPM and elapsed time at the top
  g.setFont(18.0f);
  juce::String bpmStr = juce::String::formatted("%.2f bpm", tempo);
  juce::String elapsedStr = "Elapsed: " + hhmmss(elapsed);
  int topSectionH = 40;
  auto topArea = getLocalBounds().removeFromTop(topSectionH);
  auto half = topArea;
  half.setWidth(topArea.getWidth() / 2);
  g.drawFittedText(bpmStr, half, juce::Justification::centredLeft, 1);
  // Draw elapsed time as clickable area
  auto elapsedArea = topArea.withTrimmedLeft(topArea.getWidth() / 2);
  g.drawFittedText(elapsedStr, elapsedArea, juce::Justification::centredRight, 1);
  // Store bounds for mouse interaction
  elapsedTimeBounds = elapsedArea;

  // Draw only the current quarter beat (beat in bar)
  g.setFont(48.0f);
  juce::String info = juce::String(beatInBar);
  g.drawFittedText(info, getLocalBounds().withTrimmedTop(topSectionH + 10), juce::Justification::centred, 1);
}
juce::String MainComponent::hhmmss(double s) {
  int hours = static_cast<int>(s / 3600);
  int mins = static_cast<int>((s - hours * 3600) / 60);
  int secs = static_cast<int>(s) % 60;
  return juce::String::formatted("%02d:%02d:%02d", hours, mins, secs);
}
void MainComponent::resized() {
  // Place the stay on top button at the bottom left
  int btnH = 40;
  int y = getHeight() - btnH - 10;
  stayOnTopToggle.setBounds(10, y, 130, btnH);
}

void MainComponent::mouseUp(const juce::MouseEvent &event) {
  if (elapsedTimeBounds.contains(event.getPosition())) {
    if (event.mods.isLeftButtonDown()) {
      // Toggle start/stop
      if (elapsedRunning) {
        elapsedWhenStopped += juce::Time::getMillisecondCounterHiRes() - startTime;
        elapsedRunning = false;
      } else {
        startTime = juce::Time::getMillisecondCounterHiRes();
        elapsedRunning = true;
      }
      repaint();
    } else if (event.mods.isRightButtonDown()) {
      // Reset
      elapsedWhenStopped = 0.0;
      if (elapsedRunning) {
        startTime = juce::Time::getMillisecondCounterHiRes();
      }
      repaint();
    }
  }
}
