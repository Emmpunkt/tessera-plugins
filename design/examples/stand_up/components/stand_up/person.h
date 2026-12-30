#pragma once
// Somebody at a desk, in metres: every line is a limb (outline.h) through a few places on it, {how far from the hip, how high
// from the floor, half how thick}. Change these numbers to draw another person, or another thing.
#include "outline.h"

namespace esphome::stand_up {

// Who sits there, from upright (0) to the head on the desk (1). Three poses are written down; the rest lies between two of them.
inline void sitting(Outline &o, float sunk) {
  struct Pose { Knot spine[6], head, arm[3]; };
  static const Pose KEY[] = {
      // Straight, eyes on the screen.
      {{{0, .545f, .118f}, {-.030f, .70f, .108f}, {-.030f, .86f, .114f}, {-.010f, .99f, .090f}, {.024f, 1.09f, .058f}, {.050f, 1.19f, .052f}}, {.068f, 1.258f, .122f},
       {{.020f, .930f, .066f}, {.180f, .765f, .046f}, {.52f, .800f, .036f}}},
      // A round back, the chin forward.
      {{{.020f, .545f, .118f}, {-.075f, .70f, .112f}, {-.070f, .86f, .118f}, {.030f, .975f, .096f}, {.140f, 1.030f, .062f}, {.230f, 1.066f, .052f}}, {.300f, 1.092f, .122f},
       {{.050f, .890f, .066f}, {.220f, .755f, .046f}, {.54f, .800f, .036f}}},
      // Asleep on an arm on the desk.
      {{{.040f, .545f, .118f}, {-.045f, .71f, .114f}, {.020f, .860f, .120f}, {.170f, .925f, .100f}, {.300f, .925f, .074f}, {.400f, .915f, .062f}}, {.520f, .925f, .122f},
       {{.190f, .870f, .070f}, {.390f, .800f, .050f}, {.745f, .790f, .036f}}}};
  constexpr float MID = 0.5f;
  const int i = sunk > MID;
  const float t = i ? (sunk - MID) / (1 - MID) : sunk / MID;
  const Pose &a = KEY[i], &b = KEY[i + 1];
  const auto s = [&](int n) { return mix(a.spine[n], b.spine[n], t); };
  const auto m = [&](int n) { return mix(a.arm[n], b.arm[n], t); };
  o.bent(0, {s(0), s(1), s(2), s(3), s(4), s(5)});
  o.limb(.03f, {mix(a.head, b.head, t)});
  o.bent(.05f, {mix({0, .53f, .098f}, {.03f, .53f, .098f}, sunk), {.22f, .538f, .088f}, {.40f, .530f, .076f}, {.468f, .45f, .070f}, {.470f, .28f, .058f}, {.462f, .085f, .046f}});
  o.limb(.04f, {{.465f, .046f, .046f}, {.600f, .036f, .036f}});
  o.limb(.035f, {m(0), m(1)});
  o.limb(.035f, {m(1), m(2)});
}

inline void chair(Outline &o) {
  o.bent(0, {{-.285f, 1.02f, .026f}, {-.262f, .80f, .034f}, {-.232f, .60f, .034f}, {-.190f, .44f, .030f}});
  o.limb(.05f, {{-.165f, .398f, .036f}, {.235f, .398f, .036f}});
  o.limb(.03f, {{.035f, .39f, .026f}, {.035f, .11f, .026f}});
  o.bent(.04f, {{-.200f, .066f, .017f}, {-.080f, .092f, .021f}, {.035f, .104f, .023f}, {.150f, .092f, .021f}, {.270f, .066f, .017f}});
  o.limb(.01f, {{-.205f, .030f, .030f}});
  o.limb(.01f, {{.275f, .030f, .030f}});
}

// The near half of it, without the laptop, where there is little room.
inline void desk(Outline &o, bool half) {
  const float end = half ? .810f : 1.115f, leg = half ? .760f : 1.040f;
  o.limb(0, {{.425f, .726f, .024f}, {end, .726f, .024f}});
  o.limb(.03f, {{leg, .70f, .024f}, {leg, .024f, .024f}});
  if (half) return;
  o.limb(0, {{.800f, .764f, .013f}, {.985f, .764f, .013f}});
  o.limb(.02f, {{.985f, .768f, .013f}, {1.070f, 1.020f, .013f}});
}

// Up, and another stretch each minute: both arms over the head, a lean to either side, the arms wide.
constexpr int POSES = 4;
inline void standing(Outline &o, int pose) {
  const float lean = pose == 1 ? -.42f : pose == 2 ? .42f : 0;
  // What is over the waist leans with it, further towards the top.
  const auto over = [&](float x, float y, float r) {
    const float up = y - .92f, a = lean * std::clamp(up / .30f, 0.0f, 1.0f);
    return Knot{x * std::cos(a) + up * std::sin(a), .92f - x * std::sin(a) + up * std::cos(a), r};
  };
  for (const float m : {-1.0f, 1.0f}) {
    o.bent(m < 0 ? 0 : .02f, {over(m * .088f, 1.33f, .082f), over(m * .066f, 1.14f, .078f), {m * .072f, .94f, .090f}, {m * .088f, .72f, .078f}, {m * .100f, .40f, .056f}, {m * .108f, .10f, .046f}});
    o.limb(.03f, {{m * .112f, .046f, .046f}, {m * .165f, .036f, .036f}});
  }
  o.limb(.05f, {over(-.118f, 1.370f, .062f), over(.118f, 1.370f, .062f)});
  o.limb(.05f, {over(0, 1.38f, .056f), over(0, 1.52f, .054f)});
  o.limb(.03f, {over(0, 1.615f, .122f)});
  if (pose == 0 || pose == 3) {
    for (const float m : {-1.0f, 1.0f})
      pose ? o.bent(.05f, {{m * .125f, 1.380f, .060f}, {m * .36f, 1.375f, .048f}, {m * .58f, 1.44f, .042f}, {m * .79f, 1.56f, .036f}})
           : o.bent(.05f, {{m * .130f, 1.385f, .060f}, {m * .285f, 1.60f, .048f}, {m * .245f, 1.83f, .042f}, {m * .020f, 1.965f, .038f}});
    return;
  }
  const float m = pose == 1 ? 1 : -1;
  o.bent(.05f, {over(m * .130f, 1.385f, .060f), over(m * .275f, 1.60f, .048f), over(m * .20f, 1.82f, .042f), over(-m * .06f, 1.93f, .036f)});
  o.limb(.04f, {over(-m * .120f, 1.380f, .058f), {-m * .47f, 1.09f, .046f}});
  o.limb(.02f, {{-m * .47f, 1.09f, .046f}, {-m * .16f, .945f, .038f}});
}

}  // namespace esphome::stand_up
