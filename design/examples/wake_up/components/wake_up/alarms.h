#pragma once
// The alarm clock without its glass: when each alarm rings next, and what a ring does until somebody is up. It knows nothing of the
// screen and nothing of Home Assistant, only the screen's own clock.
#include <algorithm>
#include <cstdint>
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::wake_up {

constexpr int NONE = -1, DAY = 24 * 60;  // minutes
constexpr int MOST = 3;                  // alarms

struct Alarm {
  bool there = false, on = false;
  int minute = 7 * 60;
  uint8_t days = 0;  // a bit for each day, Monday the lowest; none is once, the next time it is that hour
  bool rings_on(int weekday) const { return !days || days >> weekday & 1; }
  bool operator==(const Alarm &o) const { return there == o.there && on == o.on && minute == o.minute && days == o.days; }
};

// One morning that is left out: its date (20261231) and whose. The alarm itself stays as it is.
struct Skip {
  uint32_t date = 0;
  int32_t which = NONE;
};

inline int weekday(const tessera::LocalTime &t) { return (t.weekday + 5) % 7; }  // Monday is 0
inline uint32_t date_of(const tessera::LocalTime &t) { return t.year * 10000u + t.month * 100u + t.day; }

// The moment it is `minute` o'clock, so many days from now. On the night the clock changes a day has 23 or 25 hours, so the
// clock itself is asked what it says there. A time that night skips (2:30) becomes the one an hour later.
inline uint32_t moment(uint32_t now, int days, int minute) {
  const auto today = tessera::local_time(now);
  const uint32_t midnight = now - (today.hour * 3600 + today.minute * 60 + today.second);
  uint32_t at = midnight + days * 86400 + minute * 60;
  for (int i = 0; i < 2; ++i) {
    const auto there = tessera::local_time(at);
    int off = minute - (there.hour * 60 + there.minute);
    if (off > DAY / 2) off -= DAY;
    if (off < -DAY / 2) off += DAY;
    if (!off || (i && off < 0)) break;
    at += off * 60;
  }
  return at;
}
inline tessera::LocalTime day(uint32_t now, int days) { return tessera::local_time(moment(now, days, DAY / 2)); }

struct Week {
  Alarm alarm[MOST];
  Skip skip;

  // Whether alarm `i` rings on the day so many days from now.
  bool rings(int i, uint32_t now, int days) const {
    const Alarm &a = alarm[i];
    const auto t = day(now, days);
    return a.there && a.on && a.rings_on(weekday(t)) && !(skip.which == i && skip.date == date_of(t));
  }
  // The next time alarm `i` rings after now, 0 for never.
  uint32_t next(int i, uint32_t now) const {
    for (int d = 0; d <= 8; ++d)
      if (rings(i, now, d))
        if (const uint32_t at = moment(now, d, alarm[i].minute); at > now) return at;
    return 0;
  }
  // The alarm that rings first, or NONE.
  int first(uint32_t now) const {
    int which = NONE;
    uint32_t soonest = 0;
    for (int i = 0; i < MOST; ++i)
      if (const uint32_t at = next(i, now); at && (!soonest || at < soonest)) soonest = at, which = i;
    return which;
  }
};

// From the first tone until somebody is up. It rings for a few minutes, is still for as long as a snooze, and rings again, whether a
// hand asked for that or nobody was there; after an hour it gives up.
class Bell {
 public:
  static constexpr uint32_t RINGS = 5 * 60, GIVES_UP = 60 * 60;
  enum State : uint8_t { QUIET, RINGING, SNOOZING };
  State state = QUIET;
  int which = NONE;
  uint32_t first = 0, since = 0;  // this alarm's own moment, and when it last changed
  uint32_t done = 0;              // up to here every alarm was heard, or did not count
  uint32_t still = 9 * 60;        // a snooze

  uint32_t again() const { return since + still; }
  void ring(uint32_t now, uint32_t alarm, int whose) { state = RINGING, since = now, first = alarm, which = whose; }
  void snooze(uint32_t now) { if (state == RINGING) state = SNOOZING, since = now; }
  void up(uint32_t now) { state = QUIET, done = std::max(done, now); }

  // Once a second. True when it changed.
  bool move(uint32_t now, const Week &week) {
    if (state != RINGING)
      for (int i = 0; i < MOST; ++i)
        if (const uint32_t at = due(i, now, week); at && at > first) return ring(now, at, i), true;
    if (state == RINGING && now - since >= RINGS) return snooze(now), true;
    if (state == SNOOZING && now - first >= GIVES_UP) return up(now), true;
    if (state == SNOOZING && now >= again()) return ring(now, first, which), true;
    return false;
  }

 private:
  // An alarm whose moment has come. A screen that was off at that moment still rings when it is back within the hour: late is
  // better than never. Yesterday counts too, for a night that begins just before twelve.
  uint32_t due(int i, uint32_t now, const Week &week) const {
    for (int d = 0; d >= -1; --d) {
      if (!week.rings(i, now, d)) continue;
      const uint32_t at = moment(now, d, week.alarm[i].minute);
      if (at <= now && now - at < GIVES_UP && at > done) return at;
    }
    return 0;
  }
};

}  // namespace esphome::wake_up
