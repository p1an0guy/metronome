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
  // Add quantum input UI
  addAndMakeVisible(quantumLabel);
  addAndMakeVisible(quantumInput);
  quantumInput.setText("4");
  quantumInput.setInputRestrictions(2, "0123456789");
  quantumInput.onTextChange = [this]() { updateQuantumFromInput(); };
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

  // Calculate beat in bar (1..quantum), works for any time signature
  int quantum = q > 0 ? q : 4;
  int beatInBar = ((int)std::floor(beat)) % quantum + 1;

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

  // Draw only the current beat in bar (1..quantum)
  g.setFont(48.0f);
  juce::String info = juce::String(beatInBar);
  auto beatArea = getLocalBounds().withTrimmedTop(topSectionH + 10);
  g.drawFittedText(info, beatArea, juce::Justification::centred, 1);

  // Draw pulsing rounded rectangle under beat counter
  int rectW = 120, rectH = 40;
  int rectX = (getWidth() - rectW) / 2;
  int rectY = beatArea.getY() + 60;
  float phase = beat - std::floor(beat); // 0..1 within current beat
  float pulse = 1.0f - phase;            // 1 at start of beat, fades to 0
  juce::Colour baseColour = (beatInBar == 1) ? juce::Colours::red : juce::Colours::green;
  juce::Colour flashColour = baseColour.interpolatedWith(juce::Colours::black, 1.0f - pulse);
  g.setColour(flashColour);
  g.fillRoundedRectangle((float)rectX, (float)rectY, (float)rectW, (float)rectH, 16.0f);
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

  // Place quantum field below the elapsed time counter at the top right
  int fieldW = 60, fieldH = 24, labelW = 110, spacing = 8;
  int topSectionH = 40;
  int elapsedY = topSectionH + 8;
  int rightX = getWidth() - fieldW - 16;
  quantumLabel.setBounds(rightX - labelW, elapsedY, labelW, fieldH);
  quantumInput.setBounds(rightX, elapsedY, fieldW, fieldH);
}

void MainComponent::updateQuantumFromInput() {
  int q = quantumInput.getText().getIntValue();
  if (q > 0)
    link.setQuantum(q);
  repaint();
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
