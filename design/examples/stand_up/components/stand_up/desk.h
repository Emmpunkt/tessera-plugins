#pragma once
// A day at the desk: who sits, since when, and when they get up. No drawing in here, and one of it for the whole screen, so
// the time runs on whatever page is on the glass.
#include <algorithm>
#include <cstdint>
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::stand_up {

enum class State : uint8_t {
  AWAY,      // nobody at the desk: a tap starts the count
  SITTING,   // counting
  DUE,       // time to stand up, until a tap says so
  STANDING,  // up for a few minutes, then the count starts again by itself
};

class Desk {
 public:
  struct Stretch {
    uint32_t from, to;  // the screen's clock; `to` is 0 while it lasts
    bool up;
  };
  static constexpr uint32_t MINUTE = 60000;
  static constexpr uint32_t REPEAT = 10 * MINUTE;  // how often the reminder comes again,
  static constexpr int TIMES = 3;                  // and how often in all: then the chair is empty
  static constexpr uint32_t SLIP = 20000;          // a tap taken back this soon was a slip of the finger

  uint32_t sit_ms = 45 * MINUTE, stand_ms = 5 * MINUTE;

  State state() const { return state_; }

  // What outlives a restart of the screen: today in minutes since it began, and since when it is as it is.
  static constexpr int MOST = 64;
  struct Kept {
    uint32_t first, since;
    int32_t extra;
    uint8_t state, count;
    uint16_t from[MOST], to[MOST];  // `to` with the top bit for a time up
  };
  int changes() const { return changes_; }  // counts whatever keep() would tell differently
  Kept keep(uint32_t now, uint32_t epoch) const {
    Kept k{};
    k.first = count_ ? list_[0].from : epoch;
    k.since = epoch - (now - since_) / 1000;
    k.extra = int32_t(extra_);
    k.state = uint8_t(state_ == State::DUE ? State::SITTING : state_);  // still too long when it is back
    k.count = uint8_t(count_);
    for (int i = 0; i < count_; ++i) {
      k.from[i] = uint16_t((list_[i].from - k.first) / 60);
      k.to[i] = uint16_t(((list_[i].to ? list_[i].to : epoch) - k.first) / 60 | (list_[i].up ? 0x8000 : 0));
    }
    return k;
  }
  // Once, when the screen knows the time again. Who should have been up half an hour ago has left meanwhile.
  void restore(const Kept &k, uint32_t now, uint32_t epoch) {
    if (state_ != State::AWAY || count_ || !k.count || k.count > MOST || k.first > epoch || k.since > epoch || tessera::days_from_today(k.first) != 0) return;
    for (int i = 0; i < k.count; ++i) list_[i] = {k.first + k.from[i] * 60u, k.first + (k.to[i] & 0x7FFF) * 60u, (k.to[i] & 0x8000) != 0};
    count_ = k.count;
    const uint32_t gone = epoch - k.since, sat = (sit_ms + uint32_t(k.extra)) / 1000;
    if (State(k.state) == State::AWAY || k.state > uint8_t(State::STANDING)) return;
    if (gone > (State(k.state) == State::STANDING ? stand_ms / 1000 : sat) + REPEAT * TIMES / 1000) {
      if (State(k.state) == State::SITTING) list_[count_ - 1].to = k.since + sat;
      return;
    }
    state_ = State(k.state);
    since_ = now - gone * 1000;
    extra_ = uint32_t(k.extra);
    list_[count_ - 1].to = 0;
  }

  // A finger said: I sit, I am up, or I sit down again.
  void tap(uint32_t now, uint32_t epoch) {
    switch (state_) {
      case State::AWAY: return turn(State::SITTING, now, epoch);
      case State::SITTING:
      case State::DUE:
        sat_since_ = since_;
        sat_extra_ = extra_;
        turn(State::STANDING, now, epoch);
        return;
      case State::STANDING:
        if (now - since_ >= SLIP) return turn(State::SITTING, now, epoch);
        ++changes_;
        // As if nothing happened: the stretch of sitting goes on where it was.
        state_ = State::SITTING;
        since_ = sat_since_;
        extra_ = sat_extra_;
        if (count_ && list_[count_ - 1].up) --count_;
        if (count_) list_[count_ - 1].to = 0;
    }
  }
  // Five minutes more, from the popup.
  void later(uint32_t now) {
    if (state_ != State::DUE) return;
    ++changes_;
    state_ = State::SITTING;
    extra_ = now - since_ + 5 * MINUTE - sit_ms;
  }
  // The clock ran on. True when something changed.
  bool tick(uint32_t now, uint32_t epoch) {
    const uint32_t gone = now - since_;
    if (state_ == State::SITTING && gone >= limit()) {
      state_ = State::DUE;
      due_ = now;
      reminders_ = 1;
      return true;
    }
    if (state_ == State::DUE && now - due_ >= REPEAT * reminders_) {
      if (reminders_ < TIMES) return ++reminders_, true;
      turn(State::AWAY, now, epoch ? epoch - (now - due_) / 1000 : 0);  // they left when it first asked
      return true;
    }
    if (state_ == State::STANDING && gone >= stand_ms) return turn(State::SITTING, now, epoch), true;
    if (state_ == State::AWAY && count_ && epoch && tessera::days_from_today(list_[0].from) != 0) return count_ = 0, true;
    return false;
  }

  // How far along this stretch is, 0 to 1.
  float share(uint32_t now) const {
    if (state_ == State::DUE) return 1;
    if (state_ == State::AWAY) return 0;
    return std::min(1.0f, float(now - since_) / float(std::max<uint32_t>(1, limit())));
  }
  uint32_t left_ms(uint32_t now) const { return state_ == State::AWAY || state_ == State::DUE || now - since_ >= limit() ? 0 : limit() - (now - since_); }
  // Whole minutes as somebody counts them: the last one is "1", not "0".
  int left(uint32_t now) const { return int((left_ms(now) + MINUTE - 1) / MINUTE); }
  int been(uint32_t now) const { return int((now - since_) / MINUTE); }
  int sit_minutes() const { return int(sit_ms / MINUTE); }

  // Today, from the first time they sat down.
  int count() const { return count_; }
  const Stretch &at(int i) const { return list_[i]; }
  int ups() const {
    int n = 0;
    for (int i = 0; i < count_; ++i) n += list_[i].up;
    return n;
  }

  // A day that has been, for an example: minutes of sitting and standing in turn, the last of them going on now.
  void example(State state, const int *minutes, int n, uint32_t now, uint32_t epoch) {
    uint32_t from = epoch;
    for (int i = 0; i < n; ++i) from -= minutes[i] * 60;
    count_ = 0;
    for (int i = 0; i < n && i < MOST; ++i) {
      const uint32_t to = from + minutes[i] * 60;
      list_[count_++] = {from, i == n - 1 && state != State::AWAY ? 0 : to, i % 2 == 1};
      from = to;
    }
    state_ = state;
    since_ = now - (n ? uint32_t(minutes[n - 1]) * MINUTE : 0);
    if (state == State::DUE) due_ = now, reminders_ = 1;
  }

 private:
  uint32_t limit() const { return state_ == State::STANDING ? stand_ms : sit_ms + extra_; }
  void turn(State to, uint32_t now, uint32_t epoch) {
    ++changes_;
    if (epoch) {
      if (count_ && !list_[count_ - 1].to) list_[count_ - 1].to = std::max(epoch, list_[count_ - 1].from);
      if (count_ && tessera::days_from_today(list_[0].from) != 0) count_ = 0;  // a new day
      if (to != State::AWAY) {
        if (count_ == MOST) std::copy(list_ + 2, list_ + MOST, list_), count_ -= 2;
        list_[count_++] = {epoch, 0, to == State::STANDING};
      }
    }
    state_ = to;
    since_ = now;
    extra_ = 0;
    reminders_ = 0;
  }

  State state_ = State::AWAY;
  uint32_t since_ = 0, due_ = 0, sat_since_ = 0, sat_extra_ = 0, extra_ = 0;
  int reminders_ = 0, count_ = 0, changes_ = 0;
  Stretch list_[MOST]{};
};

}  // namespace esphome::stand_up
