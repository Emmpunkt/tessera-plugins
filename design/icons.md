# Shapes and icons

A shape is read before a word is. Use that: the form says what kind of thing it is, the icon says which one, the words say the
rest. But each has to earn its place: a shape that says nothing is furniture, an icon beside the word it repeats is noise.

## Shapes that mean something

| Shape | Says | Make it |
|---|---|---|
| A dot, `ui::mm(1)` to `ui::mm(2)` | A state (on, late, free), a colour of a line | `ui::block`, fully round, `ui::set_color(dot, Hue)`; a word beside it says the state too |
| A soft disc with an icon | What this tile or row is about | `ui::badge` |
| A pill (a fully round block with a word in it) | One short state or label: "Live", "Late", "Gate 12" | `ui::block` with a `ui::label` in it, `ui::mm(1) + ui::px(2)` of air left and right; at most one on a tile |
| A line that fills | How far, how full | `ui::level` |
| Separate pieces | Steps or places you can count: 3 of 5, seats, days | `ui::level` with `steps`, or blocks `ui::px(4)` apart |
| A ring | A share of a whole, a gauge | `ui::ring` |
| Bars, a curve | Amounts, a course | `ui::bars`, `ui::graph` |
| A filled field to the card's edges | The moment itself: a bin's colour, a line's colour | `ui::set_card_color` |
| A map, a track, a plan of the thing itself | Where something is on it | Your own points in blocks and lines; one hue, everything else in `theme::LINE` |

**One family.** Everything on a tile that has corners has the same ones: all fully round, or all a key's radius. One weight
of line. One hue. Two shapes that mean the same look the same; two that differ in meaning differ in form, not in colour alone.

## Icons

Tessera's own set of Material Design icons is on every screen: `ui::icon(0xF050F)` as the text of a label in `Font::ICON`,
`ICON_SMALL` or `ICON_LARGE`, or in a `ui::badge`. All of them, by name and code: [icon-set.md](icon-set.md). No other icon
exists on the glass, and no emoji.

**An icon is good for**

- **What it is about**, once: the badge at the head of a tile or a window. A thing without a picture or a drawing of its own
  gets one; a tile with a graph, a ring or a poster needs none.
- **The kind of a row**, when the rows differ in kind: a train, a bus, a tram. All rows the same kind: no icons.
- **A condition everybody knows by its picture**: the weather of an hour, a wind's direction (`ui::rotate`), a low battery, a lock.
  There the icon *is* the word, and stands where a word would.
- **What a key does**, when the world agrees on it: play, plus, close. Else a word.

**An icon is bad** beside its own word ("clock 14:30", "euro 0.12"), as decoration in a corner, larger than the hero while it
is not the hero, or three in a row that nobody can tell apart at two metres.

**The icon as the hero.** When the answer is a condition (rain, sun, the washing machine done), the icon may be the largest
thing: `ICON_LARGE` or a badge given a size (`lv_obj_set_size(badge, side, side)`), with the word under or beside it in
`HEADLINE`. A 4 MB board has only the weather and the common ones large: `ui::covers(ui::icon(code), Font::ICON_LARGE)`, else `ICON`.

**Size and place**

| Where | Size | Aligned |
|---|---|---|
| Head of a tile or window | `ui::badge` | Its middle on the middle of the two lines beside it |
| A row of a list | `ICON_SMALL`, or `ui::badge(..., small)` | Its middle on the middle of the words' capitals; every icon on one axis, every word on one left edge |
| In a sentence, before a number | None: say it | |
| Under a bar or beside a day | `ICON_SMALL`, in `MUTED` or the hue | On the middle of the bar |

The gap from an icon to its words is `ui::mm(2)`: closer than the words are to the next thing. An icon wears the hue of the tile
or `MUTED`; never a colour that nothing else on the tile has, except when the colour is the message (red for low).

## Hierarchy, all together

Four things make something important, in this order: **size**, **place** (top left, or alone), **weight** (`TITLE` is bold), **ink**
(`INK` over `MUTED`, a hue over both). Use one or two for a step, never all four. Then:

1. The hero: size.
2. The drawing: size and hue.
3. The name: weight.
4. Everything else: `BODY` and `MUTED`, one look for all of it.

If two things fight for the eye, do not make one louder: make the other quieter.
