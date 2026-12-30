// How long is the drive to work now, and where does it stand still? The drawing is the road itself, from home at the foot to
// work at the top: grey cars with room between them, and the ones that stand bumper to bumper in red.
//
//   flat  the words at the left, the road at the right
//   tall  the road runs through the whole tile. The time stands in the bay over it, the place of the queue in the bay under
//         it, so every word lies beside the piece of road it is about
//
// `Trip` is all there is to know of a morning. Each layout gives the words their room, lays the road through what is left by
// naming its corners, and road.h does the rest: worth taking over for a parcel, a run, a train.
#include "traffic.h"
#include "road.h"

namespace esphome::traffic {
namespace {

// Made up; in a plugin with data these are the fields of `data`, from a service that knows the roads.
struct Trip {
  int now = 47, usual = 35;  // minutes
  int queue_km = 6;          // 0: nothing stands still
  bool accident = true;
  tessera::Text road = "A2", place = "Vinkeveen";
  tessera::Text leave = "9:30";  // and how long it takes when you leave then
  int later = 36;
  void read(JsonObjectConst data) {
    now = data["now"] | now;
    usual = data["usual"] | usual;
    queue_km = data["queue_km"] | queue_km;
    later = data["later"] | later;
  }
};

class ToWork : public tessera::Tile {
 public:
  explicit ToWork(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    w_ = c.width, h_ = c.height;
    tall_ = h_ >= ui::mm(20) || (h_ >= ui::mm(12) && w_ * 10 < h_ * 16);
    ends_ = h_ >= ui::mm(24);
    page_ = h_ >= ui::mm(48) && w_ >= ui::mm(45);
    road_.make(c.parent);
    road_.place(0, 0, w_, h_);
    if (ends_) {
      home_ = ui::badge(c.parent, 0xF02DC, Hue::GREY, true);
      work_ = ui::badge(c.parent, 0xF00D6, Hue::GREY, true);
    }
    name_ = ui::label(c.parent, tall_ ? Font::TITLE : Font::BODY, tall_ ? theme::INK : theme::MUTED);
    ui::set_text(name_, *c.name ? c.name : plugin_->text("name"));
    time_ = ui::value(c.parent, Font::VALUE);
    against_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    if (tall_) {
      where_ = ui::label(c.parent, Font::TITLE);
      queue_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    }
    for (int i = 0; page_ && i < FACTS; ++i) {
      fact_[i] = ui::label(c.parent, Font::BODY_LARGE, theme::MUTED);
      answer_[i] = ui::label(c.parent, Font::BODY_LARGE);
    }
  }

  void on_state(JsonObjectConst data) override {
    trip_ = {};
    trip_.read(data);
    if (tall_) tall();
    else flat();
  }
  void on_theme() override { road_.again(); }

 private:
  static constexpr int FACTS = 2;

  // ---- The words, each in the longest form that fits. The last one is short enough for every tile.
  static std::string longest(std::initializer_list<std::string> said, Font font, int room) {
    for (const auto &s : said)
      if (ui::text_width(s, font) < room) return s;
    return *(said.end() - 1);
  }
  std::string with(const char *key, int n) const { return tessera::format(plugin_->text(key), n); }
  std::string against(Font font, int room) const {
    const int more = trip_.now - trip_.usual;
    if (more > 0) return longest({with("longer_all", more), with("longer", more), with("longer_short", more)}, font, room);
    if (more < 0) return longest({with("shorter_all", -more), with("shorter", -more)}, font, room);
    return longest({plugin_->text("as_usual_all"), plugin_->text("as_usual")}, font, room);
  }
  std::string where(Font font, int room) const {
    if (!queue()) return longest({plugin_->text("clear"), plugin_->text("clear_short")}, font, room);
    const std::string road(trip_.road.c_str()), place(trip_.place.c_str());
    return longest({tessera::fill(tessera::fill(plugin_->text("place"), "road", road).c_str(), "place", place), place}, font, room);
  }
  std::string how_long(Font font, int room) const {
    const int km = trip_.queue_km;
    if (!queue()) return "";
    if (!trip_.accident) return longest({with("queue_all", km), with("queue", km)}, font, room);
    return longest({with("queue_accident", km), with("queue_all", km), with("queue", km)}, font, room);
  }
  bool queue() const { return trip_.queue_km > 0; }

  static lv_obj_t *set(lv_obj_t *label, const std::string &words, Font font) {
    ui::set_font(label, font);
    ui::set_text(label, words);
    return label;
  }
  void set_time(int room, int high) {
    const std::string number = std::to_string(trip_.now), unit = plugin_->text("min");
    time_font_ = ui::fit(number, room, high, unit);
    ui::set_value_font(time_, time_font_);
    ui::set_value(time_, number, unit);
  }

  // ---- Flat: the words, and beside them as much road as there is room for.
  void flat() {
    const bool line = roomy(h_);
    const int name = ui::cap_height(Font::BODY), gap = ui::mm(1) + ui::px(6);
    const int least = ui::value_width(std::to_string(trip_.now), plugin_->text("min"), Font::HEADLINE);
    const int words = std::max(w_ * (w_ > 3 * h_ ? 34 : 50) / 100, least);
    const int foot = line ? name + gap : 0;
    ui::put(name_, 0, 0, words);
    set_time(words, h_ - name - gap - foot);
    ui::put(time_, 0, h_ - foot - ui::cap_height(time_font_));
    // Red is what the queue costs you; without a line for that, the time itself says it.
    const bool late = trip_.now > trip_.usual;
    if (!line && late) ui::set_color(time_, Hue::RED);
    else ui::set_color(time_, theme::INK);
    ui::show(against_, line);
    if (line) {
      ui::put(set(against_, against(Font::BODY, words), Font::BODY), 0, ui::FOOT, words);
      if (late) ui::set_color(against_, Hue::RED);
      else ui::set_color(against_, theme::MUTED);
    }

    const float left = words + ui::mm(3);
    const bool brief = (w_ - left) * 10 < h_ * 17;  // room for two bends and not for four
    const int width = std::max(ui::mm(1) + ui::px(3), h_ * (brief ? 12 : 18) / 100) & ~1, half = width / 2, middle = h_ / 2;
    const float x0 = left + half, x1 = w_ - half, y0 = half, y1 = h_ - half;
    // The bends of a short road are tight, so the queue between them is as long as it can be.
    if (brief) return road_.lay({{x0, y1}, {x0, float(middle)}, {x1, float(middle)}, {x1, y0}}, queue() ? 1 : -1, width, std::max(4, width));
    const float a = std::round(x0 + (x1 - x0) * 0.22f), b = std::round(x0 + (x1 - x0) * 0.78f), m = middle;
    road_.lay({{x0, y1}, {a, y1}, {a, m}, {b, m}, {b, y0}, {x1, y0}}, queue() ? 2 : -1, width,
              std::min({int(m - y0) * 6 / 10, h_ / 5, int(x1 - x0) / 5}));
  }

  // ---- Tall: the road first, for its level piece is what the words stand over and under.
  void tall() {
    // The ends: a house and an office in the corners, or on a small tile the road alone.
    const int side = ends_ ? place_ends() : 0, near = side ? ui::mm(1) : 0, low = std::min(w_, h_);
    const int width = (ends_ ? std::max(ui::mm(2) + ui::px(2), low * 6 / 100) : ui::mm(1) + ui::px(3)) & ~1;
    const int half = width / 2, edge = std::max(side, width) / 2;
    int bend = std::max(width * 12 / 10, low * 10 / 100);
    // A narrow tile's road goes straight up from home and straight up to work; a wide one has a bend more at both ends.
    const bool narrow = w_ < ui::mm(40) || w_ * 13 < h_ * 10;
    const int a = narrow ? edge : std::max(side + near + bend + half, w_ * 24 / 100);
    const int b = narrow ? w_ - edge : std::min(w_ - side - near - bend - half, w_ * 80 / 100);

    // From the foot up: what a page has at its foot, the queue's two lines, and over them the level piece.
    const Font strong = page_ && h_ >= ui::mm(90) ? Font::HEADLINE : w_ < ui::mm(28) ? Font::BODY : Font::TITLE;
    const Font quiet = page_ ? Font::BODY_LARGE : Font::BODY;
    const int step = ui::mm(1) + ui::px(4), under = half + ui::mm(ends_ ? 3 : 2);
    const int x = ends_ ? a + half + ui::mm(3) : width + ui::mm(2), room = w_ - x;
    int m = h_ - under - ui::cap_height(strong) - (ends_ ? step + ui::cap_height(quiet) : 0) - (page_ ? facts(x) : 0);
    if (page_) m = std::min(m, h_ * 64 / 100);
    if (narrow) m = std::min(m, h_ - side - near - half - width * 14 / 10);

    over(b - (narrow ? edge : half) - ui::mm(2), m - under, quiet);
    set(where_, where(strong, room), strong);
    if (queue()) ui::set_color(where_, Hue::RED);
    else ui::set_color(where_, theme::INK);
    const int foot = ui::put(where_, x, m + under, room);
    ui::show(queue_, ends_);
    if (ends_) ui::put(set(queue_, how_long(quiet, room), quiet), x, foot + step, room);

    const float ax = a, bx = b, my = m, inner = side + near + half;
    const float up = narrow ? h_ - inner : h_ - edge, down = narrow ? inner : edge;  // where it leaves home, and reaches work
    bend = std::min({bend, int(up - m) * (narrow ? 9 : 5) / 10, int(m - down) * (narrow ? 9 : 5) / 10});
    if (narrow) road_.lay({{ax, up}, {ax, my}, {bx, my}, {bx, down}}, queue() ? 1 : -1, width, bend);
    else road_.lay({{inner, up}, {ax, up}, {ax, my}, {bx, my}, {bx, down}, {w_ - inner, down}}, queue() ? 2 : -1, width, bend);
  }
  int place_ends() {
    int side = lv_obj_get_style_height(home_, LV_PART_MAIN);
    if (page_) side = std::clamp(h_ * 8 / 100, side, ui::mm(9));
    for (auto *end : {home_, work_}) lv_obj_set_size(end, side, side);
    lv_obj_set_pos(home_, 0, h_ - side);
    lv_obj_set_pos(work_, w_ - side, 0);
    return side;
  }
  // The bay over the road: the name, the time as large as it goes, and how that is beside other mornings.
  void over(int room, int foot, Font quiet) {
    const Font told = page_ && w_ >= ui::mm(120) ? Font::HEADLINE : quiet;  // beside a number a hand high
    const int air = ui::mm(page_ ? 3 : ends_ ? 2 : 1) + ui::px(2);
    int y = ui::put(name_, 0, 0, room);
    set_time(room * (page_ ? 85 : 100) / 100, std::min(foot - y - 2 * air - ui::cap_height(told), h_ * 36 / 100));
    y = ui::put(time_, 0, y + air);
    ui::put(set(against_, against(told, room), told), 0, y + air, room);
  }
  // At a page's foot: beside each other where that fits, else as rows with the answers on the right edge. Returns how much
  // room they take, with the air over them.
  int facts(int x) {
    const std::string leave(trip_.leave.c_str());
    const bool columns = w_ - x >= ui::mm(70);
    const std::string asked[FACTS] = {plugin_->text("usual"), tessera::fill(plugin_->text(columns ? "leave_all" : "leave"), "time", leave)};
    const std::string said[FACTS] = {with("minutes", trip_.usual), with("minutes", trip_.later)};
    const int line = ui::cap_height(Font::BODY_LARGE), row = std::max(ui::mm(6), line + ui::mm(3));
    for (int i = 0; i < FACTS; ++i) {
      ui::set_text(fact_[i], asked[i]);
      ui::set_text(answer_[i], said[i]);
      const int left = columns ? x + (w_ * 80 / 100 - x) * i / FACTS : x, foot = columns ? h_ : h_ - (FACTS - 1 - i) * row;
      ui::put(fact_[i], left, columns ? foot - 2 * line - ui::mm(2) : foot - line);
      ui::put(answer_[i], columns ? left : w_ - ui::text_width(said[i], Font::BODY_LARGE), foot - line);
    }
    return columns ? 2 * line + ui::mm(9) : row + line + ui::mm(6);
  }

  const tessera::Plugin *plugin_;
  int w_ = 0, h_ = 0;
  bool tall_ = false, ends_ = false, page_ = false;
  Trip trip_;
  Road road_;
  Font time_font_ = Font::VALUE;
  lv_obj_t *home_{}, *work_{}, *name_{}, *time_{}, *against_{}, *where_{}, *queue_{}, *fact_[FACTS]{}, *answer_[FACTS]{};
};

}  // namespace

void Traffic::setup() {
  add_tile("to_work", [this]() { return new ToWork(this); });
}

}  // namespace esphome::traffic
