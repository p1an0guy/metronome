#pragma once
#include <ableton/Link.hpp>
#include <atomic>
#include <chrono>
#include <thread>

struct LinkSnapshot {
  std::atomic<double> tempo{120.0};
  std::atomic<double> beatTime{0.0}; // global beats
  std::atomic<double> phase{0.0};    // 0..1 within current quantum
  std::atomic<bool> playing{true};   // if you enable Start/Stop Sync
  std::atomic<int> quantum{4};       // default to 4/4 bars
  std::atomic<int> peerCount{0};
  std::atomic<bool> startStopEnabled{false};
};

class LinkEngine {
public:
  explicit LinkEngine(double initialTempo = 120.0, int quantumBeats = 4)
      : link(initialTempo) {
    link.enable(true);
    link.enableStartStopSync(true); // Enable Start/Stop Sync with Ableton Link
    snapshot.startStopEnabled.store(link.isStartStopSyncEnabled());
    snapshot.quantum.store(quantumBeats);
    start();
  }
  ~LinkEngine() { stop(); }

  const LinkSnapshot &get() const noexcept { return snapshot; }
  void setTempo(double bpm) {
    auto s = link.captureAppSessionState();
    s.setTempo(bpm, link.clock().micros());
    link.commitAppSessionState(s);
    snapshot.tempo.store(bpm);
  }
  void setQuantum(int q) {
    // link.setQuantum(q); // Removed: not present in ableton::Link
    snapshot.quantum.store(q);
  }

  // Optional: start/stop sync if you choose to use it
  void setPlaying(bool shouldPlay) {
    auto s = link.captureAppSessionState();
    s.setIsPlaying(shouldPlay, link.clock().micros());
    link.commitAppSessionState(s);
    snapshot.playing.store(shouldPlay);
  }

private:
  void start() {
    running = true;
    thread = std::thread([this] {
      using clock = ableton::Link::Clock;
      double lastStoppedBeat = 0.0;
      std::chrono::microseconds lastStoppedTime{0};
      bool wasPlaying = true;
      while (running) {
        const auto q = (double)snapshot.quantum.load();
        auto s = link.captureAppSessionState();
        const auto now = link.clock().micros();
        const double bpm = s.tempo();
        const bool playing = s.isPlaying();
        double beat = 0.0;
        double phase = 0.0;

        if (playing) {
          // If just started playing, adjust lastStoppedBeat to current timeline
          if (!wasPlaying) {
            lastStoppedTime = now;
            lastStoppedBeat = s.beatAtTime(now, q);
          }
          beat = s.beatAtTime(now, q);
          phase = beat - std::floor(beat);
        } else {
          // If just stopped, record the beat and time
          if (wasPlaying) {
            lastStoppedBeat = s.beatAtTime(now, q);
            lastStoppedTime = now;
          }
          // Freeze beat at last stopped position
          beat = lastStoppedBeat;
          phase = beat - std::floor(beat);
        }
        // Debug output
        static bool lastPrintPlaying = false;
        static double lastPrintBeat = -1.0;
        if (playing != lastPrintPlaying || std::abs(beat - lastPrintBeat) > 0.01) {
          std::cout << "[LinkEngine] playing: " << playing << ", beat: " << beat << std::endl;
          lastPrintPlaying = playing;
          lastPrintBeat = beat;
        }

        wasPlaying = playing;

        snapshot.tempo.store(bpm);
        snapshot.beatTime.store(beat);
        snapshot.phase.store(phase);
        snapshot.playing.store(playing);
        snapshot.peerCount.store(0);
        snapshot.startStopEnabled.store(false);

        std::this_thread::sleep_for(std::chrono::milliseconds(8));
      }
    });
  }
  void stop() {
    running = false;
    if (thread.joinable())
      thread.join();
  }

  ableton::Link link;
  std::atomic<bool> running{false};
  std::thread thread;
  LinkSnapshot snapshot;
};
