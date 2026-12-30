#pragma once
// The cat, as outlines: sitting with her back to us and her tail hanging down, and asleep in her basket. A silhouette has to
// be right at once, so the numbers are the drawing: ears, cheeks, shoulders and hips are each a curve of their own.
#include "outline.h"

namespace esphome::cat_flap {

// Sitting, from behind: 1 high from the tips of her ears to what she sits on, x = 0 her middle.
inline Outline sitting(const Fit &fit) {
  static const Curve C[] = {
      {{.03f, .078f}, {.055f, .072f}, {.075f, .066f}},   // the top of her head
      {{.11f, .035f}, {.15f, .008f}, {.183f, .0f}},      // an ear, up
      {{.2f, .05f}, {.205f, .095f}, {.2f, .14f}},        // and down
      {{.226f, .2f}, {.21f, .262f}, {.155f, .305f}},     // her cheek
      {{.15f, .345f}, {.172f, .385f}, {.205f, .44f}},    // neck and shoulder
      {{.25f, .52f}, {.28f, .60f}, {.3f, .70f}},         // her flank
      {{.33f, .80f}, {.345f, .90f}, {.305f, 1.0f}},      // her hip
      {{.1f, 1.0f}, {-.1f, 1.0f}, {-.29f, 1.0f}},        // what she sits on
      {{-.335f, .91f}, {-.318f, .80f}, {-.282f, .69f}},
      {{-.255f, .60f}, {-.235f, .52f}, {-.198f, .44f}},
      {{-.172f, .385f}, {-.15f, .345f}, {-.155f, .305f}},
      {{-.21f, .262f}, {-.226f, .2f}, {-.2f, .14f}},
      {{-.205f, .095f}, {-.2f, .05f}, {-.183f, .0f}},
      {{-.15f, .008f}, {-.11f, .035f}, {-.075f, .066f}},
      {{-.055f, .072f}, {-.03f, .078f}, {.0f, .078f}},
  };
  return outline({0, .078f}, C, fit);
}
inline Outline hanging_tail(const Fit &fit) {
  static const Spot P[7] = {{.12f, .93f}, {.27f, 1.05f}, {.24f, 1.18f}, {.16f, 1.28f}, {.08f, 1.38f}, {.12f, 1.49f}, {.25f, 1.45f}};
  return tail(P, .085f, .06f, fit);
}

// Asleep in her basket, seen from the side and a little from above; the basket is 1 wide and BASKET high. Its back stands
// behind her and its front before her; her chin and her tail lie over the edge.
constexpr float BASKET = .64f;
inline Outline oval(Spot middle, float rx, float ry, const Fit &fit) {
  Outline o;
  for (int i = 0; i < 96; ++i) o.push_back(fit.at({middle.x + rx * std::cos(i * .06544985f), middle.y + ry * std::sin(i * .06544985f)}));
  return o;
}
inline Outline basket_back(const Fit &fit) { return oval({.5f, .24f}, .5f, .175f, fit); }
inline Outline basket_inside(const Fit &fit) { return oval({.5f, .245f}, .435f, .125f, fit); }
inline Outline basket_front(const Fit &fit) {
  static const Curve C[] = {
      {{.0f, .45f}, {.06f, .64f}, {.27f, .64f}},
      {{.42f, .64f}, {.58f, .64f}, {.73f, .64f}},
      {{.94f, .64f}, {1.0f, .45f}, {1.0f, .24f}},
      {{.985f, .235f}, {.95f, .235f}, {.935f, .245f}},
      {{.92f, .335f}, {.72f, .37f}, {.5f, .37f}},   // the edge, from the right to the left
      {{.28f, .37f}, {.08f, .335f}, {.065f, .245f}},
      {{.05f, .235f}, {.015f, .235f}, {.0f, .24f}},
  };
  return outline({0, .24f}, C, fit);
}
// 1 wide, x = 0 her cheek at the left, y = 0 what she lies on.
inline Outline asleep(const Fit &fit) {
  static const Curve C[] = {
      {{.43f, -.36f}, {.56f, -.455f}, {.70f, -.455f}},   // her back
      {{.88f, -.455f}, {.99f, -.30f}, {.995f, -.14f}},  // her hip
      {{1.0f, -.05f}, {.98f, .0f}, {.93f, .0f}},
      {{.7f, .0f}, {.4f, .0f}, {.15f, .0f}},
      {{.17f, -.06f}, {.25f, -.12f}, {.362f, -.17f}},
  };
  return outline({.362f, -.17f}, C, fit);
}
inline Outline asleep_head(const Fit &fit) {
  static const Curve C[] = {
      {{.0f, -.135f}, {.008f, -.168f}, {.025f, -.195f}},  // her cheek
      {{.012f, -.245f}, {.012f, -.29f}, {.024f, -.335f}},   // an ear
      {{.066f, -.325f}, {.11f, -.305f}, {.14f, -.28f}},
      {{.17f, -.286f}, {.2f, -.286f}, {.23f, -.278f}},      // the top of her head
      {{.262f, -.302f}, {.306f, -.32f}, {.348f, -.328f}},   // the other
      {{.36f, -.285f}, {.36f, -.24f}, {.347f, -.19f}},
      {{.375f, -.14f}, {.37f, -.07f}, {.32f, -.03f}},       // her other cheek and her chin
      {{.25f, .015f}, {.12f, .015f}, {.05f, -.03f}},
      {{.018f, -.049f}, {.0f, -.07f}, {.0f, -.1f}},
  };
  return outline({.0f, -.1f}, C, fit);
}
inline Outline asleep_tail(const Fit &fit) {
  static const Spot P[7] = {{.74f, -.09f}, {.88f, -.06f}, {.89f, .03f}, {.85f, .09f}, {.80f, .16f}, {.81f, .235f}, {.90f, .222f}};
  return tail(P, .085f, .056f, fit);
}

// The cat in front of the moon, her tail and the fence she sits on, as one shape in a square of `d`.
class OnFence {
 public:
  explicit OnFence(int d) : fence_(int(d * .685f)), thick_(std::max(2, int(lroundf(d * .022f)))), body_(sitting(fit(d)), d), tail_(hanging_tail(fit(d)), d) {}
  float operator()(float x, float y) {
    return y > fence_ && y < fence_ + thick_ ? 1 : std::max(body_(x, y), tail_(x, y));
  }

 private:
  static Fit fit(int d) { return {d * .49f, int(d * .685f) - d * .56f + 1, d * .56f}; }
  int fence_, thick_;
  Cover body_, tail_;
};
// The cat asleep, in the box of a basket `w` wide.
class Asleep {
 public:
  explicit Asleep(int w) : body_(asleep({w * .10f, w * .385f, w * .81f}), w), edge_(basket_front({0, 0, float(w)}), w),
                           head_(asleep_head({w * .075f, w * .400f, w * .90f}), w), tail_(asleep_tail({w * .10f, w * .385f, w * .81f}), w) {}
  float operator()(float x, float y) { return std::max({body_(x, y) * (1 - edge_(x, y)), head_(x, y), tail_(x, y)}); }

 private:
  Cover body_, edge_, head_, tail_;
};
// Her basket: how much of its colour the back, the inside and the front take.
class Basket {
 public:
  explicit Basket(int w) : back_(basket_back({0, 0, float(w)}), w), inside_(basket_inside({0, 0, float(w)}), w), front_(basket_front({0, 0, float(w)}), w) {}
  float operator()(float x, float y) { return over(over(.80f * back_(x, y), .45f, inside_(x, y)), 1, front_(x, y)); }

 private:
  Cover back_, inside_, front_;
};

}  // namespace esphome::cat_flap
