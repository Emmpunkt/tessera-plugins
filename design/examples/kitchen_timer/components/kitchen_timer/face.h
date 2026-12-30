#pragma once
// What the tile, the page and the window show: one timer, large, and the other as a key beside it. The same parts do the same thing
// wherever they are.
#include "kitchen_timer.h"
#include "parts.h"

namespace esphome::kitchen_timer {

class Face {
 public:
  void make(KitchenTimer *plugin, lv_obj_t *parent, int width, int height, int rows, bool full);  // rows: 0 on a page and in the window
  void show(const Moment (&timers)[TIMERS]);
  void show();                                 // the real ones
  bool tap(tessera::Point at);                 // false: nothing there, the tile opens its window
  bool drag(const tessera::Drag &drag);        // the same

 private:
  void strip(int w, int h);  // one row of cells: the time, and beside it one key, or three on a long one
  void block(int w, int h);  // the time over a line a finger takes along
  void round(int w, int h);  // the time in a ring a finger turns
  void scale(int step, float share);
  void press(int key);
  void keys(const Moment &m, const Moment &other);
  std::string to_go(const Moment &other) const;

  KitchenTimer *plugin_{};
  lv_obj_t *room_{};
  int which_ = 0;
  uint32_t touched_ = 0;
  bool chosen_ = false;

  Digits digits_;
  BigWord ready_;
  lv_obj_t *words_{};
  Box time_, words_box_;
  bool centred_ = false;

  // The line or the ring: how much is left, and what a finger takes.
  lv_obj_t *grip_{}, *line_{}, *ring_{}, *knob_{};
  Box line_box_;
  int thick_ = 0;

  Button key_[KEYS], other_;
  lv_obj_t *aside_{};  // the other one in words, where a key does not fit
  Box aside_box_, other_box_, keys_;
  int gap_ = 0, slots_ = 3;
  enum : uint8_t { ROW, STACK, TWO_ROWS } way_ = ROW;

  bool held_ = false, moved_ = false;
  int from_ = 0, step_ = 0;
  float turned_ = 0, last_ = 0;
};

}  // namespace esphome::kitchen_timer
