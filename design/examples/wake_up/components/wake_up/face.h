#pragma once
// What the tile, the page and the window show: one alarm to set, and where there is room the others beside it. The same parts do the
// same thing wherever they are.
#include "parts.h"
#include "wake_up.h"

namespace esphome::wake_up {

class Face {
 public:
  // TILE: the alarm that rings next. PAGE and WINDOW: with the others, and what is set once a month where there is room.
  enum Kind : uint8_t { TILE, PAGE, WINDOW };
  void make(WakeUp *plugin, lv_obj_t *parent, int width, int height, Kind kind, int rows = 0);  // rows: how many cells high a tile is
  void show(const Alarms &a, uint32_t now);
  bool tap(tessera::Point at);  // false: nothing there, the tile opens its window
  void drag(const tessera::Drag &drag);
  bool held() const { return held_; }

 private:
  void bare(const Box &b);  // only the time and how long is left: too small to turn a wheel
  void flat(const Box &b, bool days);  // the wheels, and beside them the rest
  void tall(const Box &b);  // the wheels, and under them the rest
  void wheels(const Box &b, int cap);
  void days(const Box &b, int disc);
  void others(const Box &b);
  void chips(const Box &b);
  void extras(const Box &b);
  void choose(const Alarms &a, uint32_t now);
  void say(const Week &week, const Bell &bell, uint32_t now);
  void turn(int minute, bool on);
  void change(const Alarm &alarm);

  WakeUp *plugin_{};
  lv_obj_t *room_{};
  bool full_ = false, held_ = false, chosen_ = false;
  int which_ = 0;
  uint32_t touched_ = 0;

  // The alarm.
  BigWord time_;  // on a bare tile
  Box time_box_;
  Wheel wheel_[2];  // hours, minutes
  bool wheels_ = false;
  lv_obj_t *colon_[2]{}, *half_{}, *left_{}, *line_{}, *words_{};
  Box left_box_, line_box_, words_box_;
  int left_cap_ = 0;
  Switch switch_;
  bool has_switch_ = false;
  Disc day_[7];
  Button skip_;
  Box skip_box_;
  int top_ = 0, foot_ = 0;  // where the alarm starts and ends, for what stands beside it

  // The others.
  struct Row { lv_obj_t *field{}, *time{}, *days{}; Switch on; Box box; } row_[MOST];
  Button chip_[MOST], add_, less_, more_, hear_, remove_;
  Box chip_box_[MOST], less_box_, more_box_, hear_box_, remove_box_;
  int at_[MOST] = {NONE, NONE, NONE};  // which alarm a chip is
  lv_obj_t *snooze_{}, *snooze_name_{}, *sound_name_{};
  Box snooze_box_;

  // The finger on a wheel.
  int turning_ = 0, start_ = 0, steps_ = 0, by_ = 0;
};

}  // namespace esphome::wake_up
