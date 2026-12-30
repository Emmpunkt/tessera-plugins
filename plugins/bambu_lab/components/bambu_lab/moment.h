#pragma once
// A moment as Home Assistant writes the state of a timestamp, "2026-12-30T06:30:00+00:00", or of a date and time helper,
// "2026-12-30 07:30:00" in the time of the house, as seconds since 1970. 0 for anything else ("unknown", "unavailable").
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::bambu_lab {

// Seconds since 1970 of a date and a time without a zone.
inline int64_t plain_seconds(int year, int month, int day, int hour, int minute, int second) {
  year -= month <= 2;
  const int era = year / 400, of_era = year - era * 400;
  const int of_year = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1, days = of_era * 365 + of_era / 4 - of_era / 100 + of_year;
  return (int64_t(era) * 146097 + days - 719468) * 86400 + hour * 3600 + minute * 60 + second;
}
// How far the screen's own time is ahead of the world's, at this moment.
inline int64_t zone(int64_t epoch) {
  const tessera::LocalTime t = tessera::local_time(uint32_t(epoch));
  return plain_seconds(t.year, t.month, t.day, t.hour, t.minute, t.second) - epoch;
}
// The digits here, at most this many, and on to what follows them. By hand: a firmware has sscanf for nothing else, and it is 25 KB.
inline bool digits(const char *&at, int most, int &out) {
  const char *from = at;
  for (out = 0; at - from < most && *at >= '0' && *at <= '9'; ++at) out = out * 10 + *at - '0';
  return at != from;
}
inline uint32_t moment(const char *said) {
  int y, mo, d, h, mi, s = 0;
  const char *p = said;
  if (!p || !digits(p, 4, y) || *p++ != '-' || !digits(p, 2, mo) || *p++ != '-' || !digits(p, 2, d)) return 0;
  if ((*p != 'T' && *p != ' ') || !digits(++p, 2, h) || *p++ != ':' || !digits(p, 2, mi)) return 0;
  if (*p == ':') digits(++p, 2, s);
  const int64_t at = plain_seconds(y, mo, d, h, mi, s);
  const char *rest = std::strpbrk(p, "+-Z");  // the zone stands behind the time
  if (!rest) return uint32_t(at - zone(at - zone(at)));
  int hours = 0, minutes = 0;
  const bool behind = *rest == '-';
  if (*rest != 'Z' && digits(++rest, 2, hours) && *rest == ':') digits(++rest, 2, minutes);
  const int ahead = hours * 3600 + minutes * 60;
  return uint32_t(behind ? at + ahead : at - ahead);
}
// Today at this time of the clock.
inline uint32_t today_at(uint32_t now, int hour, int minute) {
  const tessera::LocalTime t = tessera::local_time(now);
  const int64_t at = plain_seconds(t.year, t.month, t.day, hour, minute, 0);
  return uint32_t(at - zone(at - zone(now)));
}

}  // namespace esphome::bambu_lab
