#pragma once
// The two timers alone. It knows nothing of the glass, only milliseconds.
#include <algorithm>
#include <cstdint>

namespace esphome::kitchen_timer {

constexpr int TIMERS = 2;
constexpr int KEYS = 6, MINUTES[KEYS] = {1, 5, 10, 15, 20, 30};  // for a tap; most sizes have room for the first three
constexpr int USUAL = 10;            // what stands ready until a hand chose another

enum class State : uint8_t { REST, RUNS, PAUSED, DONE };

struct Moment {
  State state = State::REST;
  int total = 0;  // seconds it was set to
  int left = 0;   // seconds to go; under 0 it is that long ago
  int name = 0;   // the minutes it was first set to, which is what people call it: "the 10 min timer"
};

// Whether `a` wants to be looked at before `b`: what is done, then what is done soonest, then what stands still.
inline bool sooner(const Moment &a, const Moment &b) {
  const auto rank = [](const Moment &m) { return m.state == State::DONE ? 0 : m.state == State::RUNS ? 1 : m.state == State::PAUSED ? 2 : 3; };
  return rank(a) != rank(b) ? rank(a) < rank(b) : a.left < b.left;
}

class Timer {
 public:
  Moment at(uint32_t now) const {
    if (!total_) return {};
    if (paused_) return {State::PAUSED, total_, paused_, name_};
    const int32_t ms = int32_t(ends_ - now);
    return {done_ ? State::DONE : State::RUNS, total_, ms > 0 ? int((ms + 999) / 1000) : int(ms / 1000), name_};
  }
  void start(uint32_t now, int seconds, int total, int name) { total_ = total, name_ = name, ends_ = now + uint32_t(seconds) * 1000, paused_ = 0, done_ = false; }
  void pause(uint32_t now) { if (const Moment m = at(now); m.state == State::RUNS && m.left > 0) paused_ = m.left; }
  void resume(uint32_t now) { if (paused_) ends_ = now + uint32_t(paused_) * 1000, paused_ = 0; }
  void stop() { total_ = paused_ = 0, done_ = false; }
  // True at the moment it is done.
  bool move(uint32_t now) {
    if (!total_ || done_ || paused_ || int32_t(ends_ - now) > 0) return false;
    return done_ = true;
  }

 private:
  int total_ = 0, paused_ = 0, name_ = 0;
  uint32_t ends_ = 0;
  bool done_ = false;
};

// The scale a finger goes along: every minute up to a quarter of an hour, then every five up to an hour and a half.
constexpr int STEPS = 30;
inline int minutes_at(int step) { return step <= 15 ? step : 15 + (step - 15) * 5; }
inline int step_of(int minutes) { return std::min(STEPS, minutes <= 15 ? minutes : 15 + (minutes - 15 + 2) / 5); }

}  // namespace esphome::kitchen_timer
