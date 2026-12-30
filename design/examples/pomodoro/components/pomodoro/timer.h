#pragma once
// The clock of it, and nothing of the glass: 25 minutes of work, 5 of rest, and after four of them a long rest.
#include <algorithm>
#include <cstdint>

namespace esphome::pomodoro {

constexpr int ROUND = 4;  // sessions before the long break

enum class Phase : uint8_t { READY, FOCUS, REST, LONG_REST };

// The lengths a tile asks for, in minutes.
struct Rhythm {
  int focus = 25, rest = 5, long_rest = 15;
  int minutes(Phase p) const { return p == Phase::REST ? rest : p == Phase::LONG_REST ? long_rest : focus; }
};

// What there is to show at one moment.
struct Moment {
  Phase phase = Phase::READY;
  bool paused = false;
  int left = 0, total = 0;  // seconds
  int done = 0;             // sessions finished in this round, 0 to 4
  bool resting() const { return phase == Phase::REST || phase == Phase::LONG_REST; }
  bool runs() const { return phase != Phase::READY && !paused; }
  // How far it is, a step a minute, so the drawing changes once a minute and not every second.
  float share() const {
    if (phase == Phase::READY || total <= 0) return 0;
    const int minutes = (total + 59) / 60;
    return std::clamp(1 - float((left + 59) / 60) / minutes, 0.0f, 1.0f);
  }
};

class Timer {
 public:
  Rhythm rhythm;

  Moment at(uint32_t now) const {
    const uint32_t ms = left_ms(now);
    return {phase_, paused_, int((ms + 999) / 1000), int(total_ / 1000), done_};
  }
  bool ready() const { return phase_ == Phase::READY; }
  void start(uint32_t now) {
    if (phase_ == Phase::READY) begin(Phase::FOCUS, now);
    else if (paused_) paused_ = false, began_ = now;
  }
  void pause(uint32_t now) {
    if (phase_ == Phase::READY || paused_) return;
    held_ = left_ms(now);
    paused_ = true;
  }
  // The session is over, on time or because somebody says so: it counts, and the break begins.
  void rest(uint32_t now) {
    if (phase_ != Phase::FOCUS) return;
    done_ = std::min(done_ + 1, ROUND);
    begin(done_ == ROUND ? Phase::LONG_REST : Phase::REST, now);
  }
  // The break is over: the next one waits for a hand.
  void wait(uint32_t now) {
    if (phase_ == Phase::LONG_REST) done_ = 0;
    phase_ = Phase::READY;
    paused_ = false;
    began_ = now;
    total_ = held_ = 0;
  }
  void start_over(uint32_t now) {
    done_ = 0;
    wait(now);
  }
  // Moves on when the time is up, and says what ended (READY: nothing did).
  Phase move(uint32_t now) {
    if (phase_ == Phase::READY) {
      if (done_ && now - began_ > FORGOTTEN) done_ = 0;  // tomorrow is a new round
      return Phase::READY;
    }
    if (paused_ || left_ms(now)) return Phase::READY;
    const Phase over = phase_;
    if (over == Phase::FOCUS) rest(now);
    else wait(now);
    return over;
  }
  // Goes on from a moment that was shown.
  void take(const Moment &m, uint32_t now) {
    phase_ = m.phase;
    paused_ = m.paused;
    done_ = m.done;
    total_ = uint32_t(m.total) * 1000;
    held_ = uint32_t(m.left) * 1000;
    began_ = now;
  }

 private:
  static constexpr uint32_t FORGOTTEN = 2 * 60 * 60 * 1000;
  void begin(Phase phase, uint32_t now) {
    phase_ = phase;
    paused_ = false;
    total_ = held_ = uint32_t(rhythm.minutes(phase)) * 60000;
    began_ = now;
  }
  uint32_t left_ms(uint32_t now) const {
    if (phase_ == Phase::READY || paused_) return held_;
    const uint32_t gone = now - began_;
    return gone >= held_ ? 0 : held_ - gone;
  }
  Phase phase_ = Phase::READY;
  bool paused_ = false;
  int done_ = 0;
  uint32_t total_ = 0, held_ = 0, began_ = 0;  // milliseconds; `held_` was left when `began_` was now
};

}  // namespace esphome::pomodoro
