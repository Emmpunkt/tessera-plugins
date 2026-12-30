#pragma once
// A board of lamps: letters, digits and small pictures made of dots, the ones that are off just to be seen. For what lives on
// such a board: departures, a scoreboard, a pocket game, a price, a till's receipt (`Lamp::SQUARE`, `off` 0). Copy it beside
// pen.h and letters.h.
//
//   Dots board;  board.make(c.parent);
//   board.size(0, 0, w, h, 40);                        // 40 lamps across; as many rows as fit: columns(), rows()
//   board.say("PLATFORM 4", 0, 0);                     // letters are 5 by 7 lamps and take 6 across
//   board.draw({"..##..", ".####.", "######"}, 30, 9);  // a picture: # is on, + half on
//   board.done();                                      // now it is worked out and painted
#include <initializer_list>
#include "pen.h"

namespace esphome::recipes {

enum class Lamp : uint8_t { ROUND, SQUARE };

class Dots : public Drawing {
 public:
  static constexpr int LETTER = 6, LINE = 8;  // lamps from one letter to the next, and from one line of them to the next
  // `off`: how much of the colour a lamp has that is off, 0 to 100.
  void look(theme::Role role, Lamp lamp = Lamp::ROUND, int off = 9) { role_ = role, tinted_ = false, lamp_ = lamp, off_ = off; }
  void look(Hue hue, Lamp lamp = Lamp::ROUND, int off = 9) { hue_ = hue, tinted_ = true, lamp_ = lamp, off_ = off; }
  // A board in this room, its lamps in whole pixels, all the same; what is left over goes round it.
  void size(int x, int y, int w, int h, int columns) {
    pitch_ = std::max(2, w / std::max(1, columns));
    columns_ = w / pitch_, rows_ = h / pitch_;
    lamps_.assign(size_t(columns_) * rows_, 0);
    w_ = columns_ * pitch_, h_ = rows_ * pitch_;
    place(x + (w - w_) / 2, y + (h - h_) / 2, w_, h_);
  }
  int columns() const { return columns_; }
  int rows() const { return rows_; }
  static int wide(const std::string &text) { return std::max(0, LETTER * int(lv_text_get_encoded_length(text.c_str())) - 1); }
  void clear() { std::fill(lamps_.begin(), lamps_.end(), 0); }
  // How bright a lamp is, 0 to 100.
  void set(int column, int row, int bright = 100) {
    if (column >= 0 && row >= 0 && column < columns_ && row < rows_) lamps_[size_t(row) * columns_ + column] = uint8_t(bright);
  }
  // Capitals only; a letter with a mark is lit without it, and one it does not have is a gap. Returns where the next would come.
  int say(const std::string &text, int column, int row, int bright = 100) {
    uint32_t at = 0;
    while (uint32_t code = lv_text_encoded_next(text.c_str(), &at)) {
      if (const uint8_t *shape = letter(code))
        for (int x = 0; x < 5; ++x)
          for (int y = 0; y < 7; ++y)
            if (shape[x] >> y & 1) set(column + x, row + y, bright);
      column += LETTER;
    }
    return column;
  }
  void draw(std::initializer_list<const char *> lines, int column, int row, int bright = 100) {
    for (const char *line : lines) {
      for (int x = 0; line[x]; ++x)
        if (line[x] == '#' || line[x] == '+') set(column + x, row, line[x] == '#' ? bright : bright / 2);
      ++row;
    }
  }
  void done() {
    // A square leaves a hair between itself and the next one, a round lamp a little more.
    const float side = lamp_ == Lamp::SQUARE ? pitch_ - std::max(1.0f, pitch_ * .12f) : pitch_ * .84f, r = side / 2;
    mask_.fill(w_, h_, [&](float x, float y) {
      const int column = int(x) / pitch_, row = int(y) / pitch_;
      const float dx = x - (column + .5f) * pitch_, dy = y - (row + .5f) * pitch_;
      const float in = lamp_ == Lamp::ROUND ? r - std::sqrt(dx * dx + dy * dy) : r - std::max(std::fabs(dx), std::fabs(dy));
      return std::clamp(in + .5f, 0.0f, 1.0f) * std::max<int>(lamps_[size_t(row) * columns_ + column], off_) / 100.0f;
    });
    again();
  }

 protected:
  void paint(const Pen &pen) override {
    const lv_color_t c = tinted_ ? ui::hue(hue_) : ui::color(role_);
    if (mask_.made()) return mask_.draw(pen, 0, 0, c);
    // Without room for a picture of it: only the lamps that are on, one by one.
    const int side = std::max(1, pitch_ - std::max(1, pitch_ / 6));
    for (int row = 0; row < rows_; ++row)
      for (int column = 0; column < columns_; ++column)
        if (const int on = lamps_[size_t(row) * columns_ + column])
          pen.rect(column * pitch_, row * pitch_, side, side, lamp_ == Lamp::ROUND && side > 2 ? LV_RADIUS_CIRCLE : 0, c, lv_opa_t(255 * on / 100));
  }

 private:
  // Five columns, the top lamp in the lowest bit.
  static const uint8_t *letter(uint32_t code) {
    static constexpr uint8_t DIGIT[][5] = {
        {0x3E, 0x51, 0x49, 0x45, 0x3E}, {0x00, 0x42, 0x7F, 0x40, 0x00}, {0x42, 0x61, 0x51, 0x49, 0x46}, {0x21, 0x41, 0x45, 0x4B, 0x31},
        {0x18, 0x14, 0x12, 0x7F, 0x10}, {0x27, 0x45, 0x45, 0x45, 0x39}, {0x3C, 0x4A, 0x49, 0x49, 0x30}, {0x01, 0x71, 0x09, 0x05, 0x03},
        {0x36, 0x49, 0x49, 0x49, 0x36}, {0x06, 0x49, 0x49, 0x29, 0x1E}};
    static constexpr uint8_t CAPITAL[][5] = {
        {0x7E, 0x11, 0x11, 0x11, 0x7E}, {0x7F, 0x49, 0x49, 0x49, 0x36}, {0x3E, 0x41, 0x41, 0x41, 0x22}, {0x7F, 0x41, 0x41, 0x22, 0x1C},
        {0x7F, 0x49, 0x49, 0x49, 0x41}, {0x7F, 0x09, 0x09, 0x09, 0x01}, {0x3E, 0x41, 0x49, 0x49, 0x7A}, {0x7F, 0x08, 0x08, 0x08, 0x7F},
        {0x00, 0x41, 0x7F, 0x41, 0x00}, {0x20, 0x40, 0x41, 0x3F, 0x01}, {0x7F, 0x08, 0x14, 0x22, 0x41}, {0x7F, 0x40, 0x40, 0x40, 0x40},
        {0x7F, 0x02, 0x0C, 0x02, 0x7F}, {0x7F, 0x04, 0x08, 0x10, 0x7F}, {0x3E, 0x41, 0x41, 0x41, 0x3E}, {0x7F, 0x09, 0x09, 0x09, 0x06},
        {0x3E, 0x41, 0x51, 0x21, 0x5E}, {0x7F, 0x09, 0x19, 0x29, 0x46}, {0x46, 0x49, 0x49, 0x49, 0x31}, {0x01, 0x01, 0x7F, 0x01, 0x01},
        {0x3F, 0x40, 0x40, 0x40, 0x3F}, {0x1F, 0x20, 0x40, 0x20, 0x1F}, {0x3F, 0x40, 0x38, 0x40, 0x3F}, {0x63, 0x14, 0x08, 0x14, 0x63},
        {0x07, 0x08, 0x70, 0x08, 0x07}, {0x61, 0x51, 0x49, 0x45, 0x43}};
    static constexpr struct { uint16_t code; uint8_t shape[5]; } SIGN[] = {
        {'!', {0x00, 0x00, 0x5F, 0x00, 0x00}}, {'\'', {0x00, 0x00, 0x07, 0x00, 0x00}}, {'%', {0x23, 0x13, 0x08, 0x64, 0x62}},
        {'+', {0x08, 0x08, 0x3E, 0x08, 0x08}}, {',', {0x00, 0x50, 0x30, 0x00, 0x00}}, {'-', {0x08, 0x08, 0x08, 0x08, 0x08}},
        {'.', {0x00, 0x60, 0x60, 0x00, 0x00}}, {'/', {0x20, 0x10, 0x08, 0x04, 0x02}}, {':', {0x00, 0x36, 0x36, 0x00, 0x00}},
        {'?', {0x02, 0x01, 0x51, 0x09, 0x06}}, {'*', {0x14, 0x08, 0x3E, 0x08, 0x14}}, {'=', {0x14, 0x14, 0x14, 0x14, 0x14}},
        {0xB0, {0x00, 0x07, 0x05, 0x07, 0x00}}, {0x20AC, {0x14, 0x3E, 0x55, 0x41, 0x22}}};
    // The Latin letters with a mark, by the letter under it.
    static constexpr char PLAIN[] = "AAAAAAACEEEEIIIIDNOOOOO*OUUUUY.SAAAAAAACEEEEIIIIDNOOOOO/OUUUUY.Y"
                                    "AAAAAACCCCCCCCDDDDEEEEEEEEEEGGGGGGGGHHHHIIIIIIIIIIIIJJKKKLLLLLLLLLLNNNNNNNNNOOOOOOOORRRRRRSSSSSSSSTTTTTTUUUUUUUUUUUUWWYYYZZZZZZS";
    if (code >= 0xC0 && code < 0xC0 + sizeof(PLAIN) - 1) code = uint8_t(PLAIN[code - 0xC0]);
    if (code >= 'a' && code <= 'z') code -= 'a' - 'A';
    if (code >= '0' && code <= '9') return DIGIT[code - '0'];
    if (code >= 'A' && code <= 'Z') return CAPITAL[code - 'A'];
    for (const auto &s : SIGN)
      if (s.code == code) return s.shape;
    return nullptr;
  }
  theme::Role role_ = theme::INSTRUMENT_INK;
  Hue hue_ = Hue::ORANGE;
  bool tinted_ = false;
  Lamp lamp_ = Lamp::ROUND;
  int off_ = 9, pitch_ = 4, columns_ = 0, rows_ = 0, w_ = 0, h_ = 0;
  tessera::List<uint8_t> lamps_;
  Mask mask_;
};

}  // namespace esphome::recipes
