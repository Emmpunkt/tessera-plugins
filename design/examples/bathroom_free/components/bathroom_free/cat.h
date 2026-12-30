#pragma once
// A cat that sits with its back to you, as a silhouette: how much of a pixel it covers, for Strips or a Mask of 80 by 100.
#include <algorithm>
#include <cmath>

namespace esphome::bathroom_free {

// px, py: a pixel's middle; high: the cat's height in pixels. Every part gives how deep inside it a point lies, in shares of that
// height, and the deepest of them counts: so parts that touch become one shape without a seam.
inline float cat(float px, float py, float high) {
  const float x = px / high - 0.34f, y = py / high, a = std::fabs(x);  // left and right are the same, but for the tail
  const auto oval = [&](float cy, float rx, float ry) { return (1 - std::hypot(x / rx, (y - cy) / ry)) * std::min(rx, ry); };
  // How far to the right of the line from one point to the next.
  const auto side = [&](float x1, float y1, float x2, float y2) {
    return ((x2 - x1) * (y - y1) - (y2 - y1) * (a - x1)) / std::hypot(x2 - x1, y2 - y1);
  };
  const float head = oval(.245f, .160f, .130f);
  const float ear = std::min({side(.02f, .15f, .125f, .02f), side(.125f, .02f, .162f, .25f), side(.162f, .25f, .02f, .15f)});
  // From the neck down it widens, slowly at both ends.
  const float t = std::clamp((y - .32f) / .50f, 0.0f, 1.0f), half = .110f + .180f * t * t * (3 - 2 * t);
  const float back = y > .28f ? std::min((half - a) * .92f, .86f - y) : -1;
  const float seat = std::min(oval(.83f, .300f, .230f), .995f - y);
  // The tail lies round its side, the tip up.
  const float round = y > .74f && x > .1f ? .034f - std::fabs(std::hypot(x - .20f, y - .74f) - .221f) : -1;
  const float tip = .034f - std::hypot(x - .421f, y - std::clamp(y, .66f, .74f));
  return std::max({head, ear, back, seat, round, tip}) * high + 0.5f;
}

}  // namespace esphome::bathroom_free
