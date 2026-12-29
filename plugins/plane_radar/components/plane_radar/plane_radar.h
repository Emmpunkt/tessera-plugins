#pragma once
#include "esphome/core/component.h"
#include "esphome/components/smart_display/plugin_api.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace esphome::plane_radar {

constexpr int MOST = 16;                 // the fetch's `limit`
// How often the service is asked. It allows 500 questions a day for one home, whatever the number of screens, so only a
// radar on a lit glass asks: every minute at first, and every three once it has been in view for ten minutes. The turns
// are those of the clock, the same on every screen, so screens with one place and range share the app's one answer:
// about 490 questions for radars in view all day.
constexpr uint32_t TURN = 60, SLOW_TURN = 180, FRESH = 10 * 60;
constexpr float AHEAD = SLOW_TURN;       // how long an aircraft is moved along its course without being heard again
constexpr uint32_t OLD = 5 * 60;         // positions older than this are none
constexpr uint32_t PATIENCE = 20;         // a first answer takes a few seconds: after these the app is not there
constexpr float PI = 3.14159265f;

struct Plane {
  char hex[8] = "", flight[10] = "", reg[10] = "", type[6] = "";
  float lat = 0, lon = 0, gs = 0, track = 0, rate = 0;
  int alt = 0;          // feet
  bool ground = false, moving = false;
  // Where it is now, from the place: east and north in nautical miles, its distance and bearing.
  float east = 0, north = 0, dist = 0, bearing = 0;
};

struct Sky {
  Plane p[MOST];
  int n = 0;
  float lat0 = 0, lon0 = 0;
  bool placed = false;      // the place has a position
  bool waiting = true;      // no answer yet
  bool failed = false;      // the service gives none for now
  bool unheard = false;     // nor does the app answer
  uint32_t since = 0;       // since when it waits
  uint32_t at = 0;          // when the positions were heard, on the screen's clock
  uint32_t turn = 0;        // the moment of its last question (PlaneRadar::hear)
  uint32_t heard = 0;       // which answer these aircraft are of
  char key[28] = "";       // the question they answer: the place, rounded, and the range

  // There are aircraft, or the lack of them, to speak of.
  bool known() const { return placed && !waiting && !failed; }
  // What it says when it knows of no aircraft, as a key of the texts, and what that means, in the line under it.
  const char *why() const {
    return !placed ? "no_place" : failed ? "no_data" : unheard ? "no_app" : waiting ? "waiting" : nullptr;
  }
  const char *why_hint() const {
    return !placed ? "no_place_hint" : failed ? "no_data_hint" : unheard ? "no_app_hint" : waiting ? "waiting_hint" : nullptr;
  }

  void place(JsonObjectConst data) {
    JsonObjectConst at = data["entities"]["place"]["attributes"];
    placed = at["latitude"].is<float>() && at["longitude"].is<float>();
    if (placed) lat0 = at["latitude"].as<float>(), lon0 = at["longitude"].as<float>();
  }

  void read(JsonArrayConst items);   // the aircraft of an answer, heard now

  // Every aircraft moved along its course for the seconds since it was heard (at most AHEAD), and where it then is.
  void now(uint32_t epoch) {
    const float dt = at && epoch > at ? std::min<float>(AHEAD, epoch - at) : 0;
    const float k = std::cos(lat0 * PI / 180);
    for (int i = 0; i < n; ++i) {
      Plane &q = p[i];
      float lat = q.lat, lon = q.lon;
      if (q.moving && dt > 0) {
        const float miles = q.gs * dt / 3600, rad = q.track * PI / 180;
        lat += miles * std::cos(rad) / 60;
        lon += miles * std::sin(rad) / (60 * std::max(0.1f, k));
      }
      q.east = (lon - lon0) * 60 * k;
      q.north = (lat - lat0) * 60;
      q.dist = std::sqrt(q.east * q.east + q.north * q.north);
      q.bearing = std::fmod(std::atan2(q.east, q.north) * 180 / PI + 360, 360);
    }
  }

  // The aircraft a part shows when nobody chose one: the nearest in the air, else the nearest; -1 for none.
  int nearest() const {
    int best = -1;
    for (int i = 0; i < n; ++i)
      if (best < 0 || (p[i].ground == p[best].ground ? p[i].dist < p[best].dist : !p[i].ground)) best = i;
    return best;
  }
  int find(const char *hex) const {
    for (int i = 0; i < n; ++i)
      if (!strcmp(p[i].hex, hex)) return i;
    return -1;
  }
};

// What is known of one aircraft beyond its position: its photo, its route and what it is. Asked by the screen for the
// aircraft it shows (fetches the screen asks for, plugin API 0.27), kept for the last few.
struct Details {
  char hex[8] = "";
  uint32_t asked[3] = {};   // the questions of its photo, its route and its aircraft
  bool answered[3] = {};
  char photo[160] = "", by[48] = "";
  char airline[48] = "", from[8] = "", from_city[40] = "", to[8] = "", to_city[40] = "";
  char maker[32] = "", model[40] = "", owner[48] = "";
};

// The plugin: an ESPHome component and a tessera::Plugin. It registers the radar tile, its card and its popup, and
// keeps the details of the aircraft its parts showed last.
class PlaneRadar : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  void on_message(JsonObjectConst message) override;
  void on_standby(bool dark) override;
  // The aircraft around a radar's place, asked again when its turn has come; each part calls it in its on_tick.
  void hear(Sky &sky, int range, uint32_t epoch);
  // The details of an aircraft, each asked for once when it is not known yet: its route always, its photo and type
  // with `full` (the aircraft a part shows large); nullptr for no aircraft.
  const Details *details(const char *hex, const char *callsign, bool full = true);
  // What the tile that opens the card hands it (a card gets the tile's data, not its options).
  int card_range = 13;
  bool card_aviation = false;

 private:
  static constexpr size_t KEPT = 24;   // the card's list asks the route of each row
  tessera::List<Details> kept_;          // in PSRAM: a few hundred bytes each
  int next_ = 0;
  // One question for the service, a place and a range, and its last answer: the parts of a page that ask the same share it.
  struct Feed {
    char key[28] = "";
    uint32_t asked = 0, turn = 0;   // the message on its way, and the turn it was asked in
    uint32_t count = 0;             // the answers so far
    bool failed = false;
    Sky sky;
  };
  static constexpr size_t FEEDS = 3;
  Feed *feed(const char *key);
  tessera::List<Feed> feeds_;            // in PSRAM: about a kilobyte each
  bool dark_ = false;
  uint32_t since_ = 0, seen_ = 0;        // since when a radar is in view, and when one last was
};

}  // namespace esphome::plane_radar
