#pragma once
// What a tile and its window show, at every size: the tomato, the minutes left, and what comes after.
#include "fruit_view.h"
#include "timer.h"

namespace esphome::pomodoro {

class Pomodoro;

// What a finger touched.
enum class Key : uint8_t { NONE, MAIN, STOP, REST, SKIP, OVER };

// The fruit itself, and the vine with the four of a round.
class Fruits : public Drawing {
 public:
  Fruits() : behind_(all_) { all_ = this; }
  ~Fruits() override {
    Fruits **f = &all_;
    while (*f != this) f = &(*f)->behind_;
    *f = behind_;
  }
  // On a board without PSRAM there is memory for one: a window takes it from the tiles behind it, a popup from both.
  struct InFront {
    explicit InFront(int level) : level(level) { ++open_[level], make_way(); }
    ~InFront() { --open_[level]; }
    InFront(const InFront &) = delete;
    InFront &operator=(const InFront &) = delete;
    const int level;
  };
  int level = 0;  // 0 a tile, 1 the window, 2 a popup
  struct Place { int x = 0, y = 0, size = 0; };
  Place hero, vine;  // `vine`: the first of the four; each next one stands step() further
  int step() const { return vine.size * 112 / 100; }
  static int vine_width(int size) { return size * 112 / 100 * (ROUND - 1) + size; }
  void show(const Moment &m, lv_color_t ground);

 protected:
  void paint(const Pen &pen) override;

 private:
  static bool covered(int level) { return !ui::pictures() && (open_[2] ? 2 : open_[1] ? 1 : 0) > level; }
  static void make_way();
  static inline Fruits *all_ = nullptr;
  static inline int open_[3]{};
  Fruits *behind_;
  bool cut_hangs() const { return now_.resting() && !hero.size; }  // without a large fruit the break is on the vine
  Moment now_;
  int chambers_ = CHAMBERS;
  float share_ = -1;
  lv_color_t ground_{};
  WholeFruit whole_, small_;
  CutFruit cut_;
};

// "Next: number {n} of {of}", with the sessions of a round for `of`.
inline std::string counted(const char *text, int n) {
  return tessera::format(tessera::fill(text, "of", std::to_string(ROUND)).c_str(), n);
}

class Face {
 public:
  // `name`: what a tile that has not begun is called; a window's bar has said it already ("").
  void make(const Pomodoro *plugin, lv_obj_t *parent, int width, int height, bool page, const char *name);
  void show(const Moment &m, const Rhythm &rhythm, uint32_t epoch, lv_color_t ground);
  void is_window() { fruits_.level = 1; }
  void look_changed() { looked_ = false, fruits_.again(); }
  bool has_keys() const { return keys_ > 0; }
  Key touched(tessera::Point at) const;

 private:
  static constexpr int KEYS = 3;
  struct Spot { int x = 0, y = 0, w = 0, h = 0; };

  void flat();
  void block();
  void standing();
  void page();
  void page_lying();
  void page_standing();
  void keys_at(int x, int y, int w, int most);
  void paint_keys(const Moment &m);
  void words(const Moment &m, const Rhythm &rhythm, uint32_t epoch);
  const char *text(const char *key) const;
  lv_obj_t *say(Font font, theme::Role role = theme::MUTED);
  static int fruit_in(int high, int wide);  // the widest that fits, and that this board has the memory for
  int number_height() const { return ui::cap_height(number_font_); }
  // The largest digits for two of them; the word beside them goes where it would make them small.
  void fit_number(int width, int height);

  const Pomodoro *plugin_ = nullptr;
  lv_obj_t *parent_ = nullptr;
  int w_ = 0, h_ = 0;
  Shape shape_ = Shape::CELL;
  bool window_ = false;
  bool low_ = false;    // no room for a second line under the number
  bool aside_ = false;  // the second line stands beside the first
  bool unit_ = true;    // "min" beside the number
  bool looked_ = false;
  tessera::Text given_name_;
  Fruits fruits_;
  lv_obj_t *name_{}, *line_{}, *next_{}, *number_{};
  Font number_font_ = Font::VALUE, name_font_ = Font::TITLE, next_font_ = Font::BODY, key_font_ = Font::BODY_LARGE;
  uint32_t until_ = 0;
  Spot row_;
  int keys_ = 0;  // the most there is room for
  Key key_[KEYS]{};
  Spot spot_[KEYS];
  int8_t loud_[KEYS]{-1, -1, -1};
  lv_obj_t *block_[KEYS]{}, *word_[KEYS]{};
};

}  // namespace esphome::pomodoro
