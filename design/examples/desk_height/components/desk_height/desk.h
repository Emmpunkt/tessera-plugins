#pragma once
// What the screen knows of one desk: how high it stands, where it was sent, whether it moves. No drawing in here. It lives in
// the plugin and not in the tile, so "Standing since 14:10" and a desk on its way outlive a turned page.
#include <cmath>
#include <cstdint>
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::desk_height {

class Desk {
 public:
  enum class Is : uint8_t {
    STILL,   // as it was left
    SENT,    // asked to move, and nothing moved yet
    MOVING,  // on its way
    SHORT,   // stopped before it was there, and not by us: a drawer, a chair, a hand on its own keys
    STUCK,   // asked, and it never moved
  };
  static constexpr float NONE = NAN;

  tessera::Text entity;
  float height = NONE;  // centimetres, as Home Assistant told last
  float target = NONE;  // where it was sent, while it is on its way
  uint32_t since = 0;   // when it came to stand where it stands, 0 when nobody knows

  // Today, out of Home Assistant's own statistics of the height: the minutes stood in each hour, and until when that was counted.
  uint8_t stood[24]{};
  uint32_t counted = 0, asked_at = 0, id = 0;
  float unit = 1;       // how many centimetres go in one of the sensor's own

  Is is() const { return is_; }
  bool known() const { return std::isfinite(height); }
  bool on_its_way() const { return is_ == Is::SENT || is_ == Is::MOVING; }
  bool rises() const { return std::isfinite(target) ? target > height : up_; }
  // Whole seconds, never "0 seconds" for something that still has to happen.
  int seconds_to(float cm) const { return std::max(1, int(std::ceil(std::fabs(cm - height) / speed_))); }

  // A height came in. `moves`: the entity itself says that it is opening or closing. `updated`: when it last changed.
  void heard(float cm, bool moves, bool up, uint32_t updated, uint32_t now) {
    says_ = moves;
    if (moves) is_ = Is::MOVING, moved_ = now, up_ = up;
    if (!known()) return void((height = cm, since = updated));
    const float by = cm - height;
    if (std::fabs(by) < 0.4f) return;
    // How fast this desk is, learned while it runs. A report that came late says nothing.
    const float took = (now - moved_) / 1000.0f;
    if (is_ == Is::MOVING && took > 0.3f && took < 2.0f) speed_ = std::clamp(speed_ * 0.7f + std::fabs(by) / took * 0.3f, 1.5f, 8.0f);
    up_ = by > 0;
    height = cm;
    moved_ = now;
    is_ = Is::MOVING;
  }
  // Once a second.
  void tick(uint32_t now, uint32_t epoch) {
    if (is_ == Is::SENT && now - moved_ > 8000) is_ = Is::STUCK, target = NONE;
    if (is_ != Is::MOVING || says_ || now - moved_ < 2500) return;
    is_ = std::isfinite(target) && std::fabs(height - target) > 2.5f ? Is::SHORT : Is::STILL;
    target = NONE;
    since = epoch;
  }
  void sent(float to, uint32_t now) { target = to, is_ = Is::SENT, moved_ = now; }
  void refused() { target = NONE, is_ = Is::STUCK; }
  // By our own stop: it runs out and then just stands there.
  void halted() {
    target = NONE, says_ = false;
    if (is_ == Is::SENT) is_ = Is::STILL;
  }
  void seen() { if (is_ == Is::SHORT || is_ == Is::STUCK) is_ = Is::STILL; }

 private:
  Is is_ = Is::STILL;
  bool up_ = false, says_ = false;
  uint32_t moved_ = 0;
  float speed_ = 3.8f;  // centimetres a second: an Idasen and most Linak desks
};

}  // namespace esphome::desk_height
