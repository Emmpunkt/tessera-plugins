# How each size is built

A tile's room is `context.width` by `context.height`; the card's own margin is already off. Never decide by
`context.columns`: a cell is 130 by 39 pixels on a 2.8-inch screen and 416 by 127 on a 4.3-inch one. Decide by
millimetres and by shape:

```cpp
tall_ = h_ >= ui::mm(26) || h_ * 10 > w_ * 7;            // words over the drawing; else words beside it
page_ = tall_ && h_ >= ui::mm(48) && w_ >= ui::mm(50);   // room for facts, hours, a longer list
```

What a tile gets on the bench's four screens, on the grid each of them starts with (measured; a person may choose another grid, so plan
with these and never write them in the code):

| Size | 2.8-inch (CYD) | 4-inch square | 4.3-inch standing | 10-inch |
|---|---|---|---|---|
| 1x1 | 130 x 39, 23 x 7 mm | 192 x 92, 28 x 14 mm | 416 x 127, 48 x 15 mm | 218 x 109, 36 x 18 mm |
| 2x1 | 284 x 39, 50 x 7 mm | 422 x 92, 62 x 14 mm | | 470 x 109, 78 x 18 mm |
| 1x2 | 130 x 92, 23 x 16 mm | 192 x 222, 28 x 33 mm | 416 x 300, 48 x 34 mm | 218 x 253, 36 x 42 mm |
| 2x2 | 284 x 92, 50 x 16 mm | 422 x 222, 62 x 33 mm | | 471 x 253, 78 x 42 mm |
| The page | 284 x 149, 50 x 26 mm | 422 x 351, 62 x 52 mm | 416 x 644, 48 x 74 mm | 1228 x 685, 205 x 114 mm |

Four rooms to design for, then: the CYD's cell (7 mm high: two lines and no more), a flat one, a tall one, a page.

## Flat: a cell, or two beside each other

Wider than it is high. Words at the left, the drawing at the right, both from the top to the foot.

```
Power now       ▂▁▁▂▄█
€ 0.12          ██████      name at the top, hero on the foot (or over one quiet line)
Until 16:00     ██████
```

- The words take half the width, a third when the tile is more than three times as wide as high.
- Under `ui::mm(10)` of height (one cell of a 2.8-inch screen) there are **two** lines of words: name and hero. The hue of
  the drawing says the rest.
- No room for a drawing beside the words? Then the hero alone, as large as it goes, is better than both small.

- **Work the hero out last and give it all that is left.** First the quiet words and the drawing get their least room, then
  `ui::fit(number, all the width beside the drawing, all the height between the words, unit)`. Never choose its font by hand and never
  hand `fit` a share "to be safe": a hero with empty room over or beside it, more than half its own height, is too small. This is what
  goes wrong most in a cell, a wide cell and a standing tile.
- **A score, a time or a range is one number.** "2-1" large says it at once; a 2 in one corner and a 1 in the other is a riddle.

- **A wide cell has two sides.** With words at the left and nothing at the right it is a small tile that was stretched. The
  right side takes the drawing, or the answer to the second question (how long still, set as a number on the right edge), or
  what comes after it. Nothing to put there? Then the hero takes the width: a size larger, over more of it.

## Tall: two cells high or more

Words over the drawing, which takes everything that is left and the whole width.

```
Bitcoin                +4.2%      name in TITLE; at the right at most one short thing
$66,214                           hero: about a quarter of the height, never over 3/4 of the width

        ____/\_/                  drawing: at least 40 % of the height
  _/\__/
```

A narrow tile twice as high as wide (a page standing up) has room left over a round or square drawing: the drawing keeps the
foot and the width, and the answer in words, large, takes the room over it.

A page nearly as wide as high (the 4-inch) has two ways, and one thing decides. A tall thing (a glass, a person, a plant) stands
at the right over the whole height, words at the left. A wide or round one keeps the foot, words over it. Never a small thing in the
middle with words on every side.

## Page: the whole page, or a large tile of a 10-inch screen

`full` says that a tile has the page, not that it is large: on the CYD a page is 27 mm high, about one large cell of a 10-inch. Under
`ui::mm(35)` a page is laid out as a tall tile, with one line more at most.

As tall, then in this order while there is room: words under the drawing (hours, days), facts at the foot (at most four, a
quiet word over a value, on equal columns from the left edge). The hero grows first: a page whose largest letters are as
large as a cell's is not designed.

A list on a page takes the rows that fit **whole**, each at least `ui::mm(7)` high, and stands on the foot. With room for
twelve rows and data for four, the four get more height; they do not huddle at the top.

## Large glass

A tile of 3 by 2 cells and more on a 10-inch screen is as large as a whole 4-inch screen, and is read from further away. It is
the size that goes wrong most: the small tile's words, in a corner, with a white field around them.

- The hero takes a quarter to a third of the height, the drawing half of the area.
- Split it into two or three areas, on columns, each with one job, and let every area reach the foot: words and hero at the left,
  the drawing in the middle or at the right, a list as a column of its own.
- `BODY_LARGE` for everything that is read. `BODY` only under a drawing, and not at all on a 10-inch page.
- Look at the picture and lay a hand over the used part. If a third of the tile stays bare, the hero is too small or the list is
  too tight: spread its rows, enlarge the number. Do not add things to fill it.

## Keys on a tile

A tile that works something (a desk, a timer, a thermostat) is still about its value: the height, the time left, the degrees.

- The value keeps the hero's place and size. Its keys take at most a third of the tile, in one row at the foot or one column at
  the right, each at least `ui::mm(9)` high.
- The tap on the tile itself is the one thing somebody does with it. For what is read that is the window; for a timer, a counter or a
  switch it is start, one more, on. Then keep what breaks something off (stop, back to zero) in the window, never behind a second tap.
- A key in a hue has `ui::pigment(hue)` as its ground: `ui::hue` is lifted on the dark look, and white is weak on it.
- **Its words never touch its ends.** At least a third of the key's height, up to `ui::mm(3)`, stays free on both sides, in every language.
  What does not fit loses its icon first, then goes on two lines, then becomes the icon alone, or a shorter word. Never a smaller font than BODY.
- **Its ink follows its ground**: white on the accent and most hues, dark on orange, yellow and a pale ground. White on `theme::TRACK` is
  not there at all in the light look. `Key` in [key.h](recipes/components/recipes/key.h) does both, the air and the ink: copy it and make every key with it.
- **Keys in one row have one size of word**: the one that fits the longest of them (`most` in `Key::place`).
- As few as that size can carry: none on a cell (a tap opens the window), one or two on a tall tile, three or four on a page.
  All the others live in the window.
- One is the main one (`windows.md`, "Keys"). A grid of equal keys is a remote control: nobody sees what it is set to.

## Distances

| Between | Take |
|---|---|
| A name and the value under it, a value and its caption | `ui::mm(1) + ui::px(3)` to `ui::mm(2)` |
| Two groups (the words and the drawing) | `ui::mm(3)` to `ui::mm(5)`: at least twice the distance inside a group |
| Two columns | `ui::mm(2)` on a cell, `ui::mm(5)` on a page |
| A hero larger than `VALUE` and what stands over and under it | `ui::mm(2)` on a cell, a tenth of its own height on a page, and more |

**A word that is not yours has any length.** Bench the longest and the shortest one there is, on the smallest screen too. A hero that
would shrink below `VALUE` while there is height left is broken over two or three lines, where the data says it may, each line at the size
of the widest; a line of small print in an empty tile is no hero. A sentence of two lines breaks near its middle, never with one word
alone on the last line: find the narrowest width that still gives two lines and give the label that.

Take that air off the height **before** you ask `ui::fit` for a hero. As large as it goes, and then touching the line over it, is not large but
stuck.

Measure from what is seen: `ui::put` places a label by the top of its capitals and returns the foot of them. A label's own
box has air above and under its letters, which is why tiles laid out with `lv_obj_set_pos` alone look uneven.

```cpp
int y = ui::put(name_, 0, 0, w_);              // the capitals touch the top of the room
y = ui::put(price_, 0, y + ui::mm(2));
lv_obj_set_pos(line_, 0, y + ui::mm(3));
lv_obj_set_size(line_, w_, h_ - y - ui::mm(3));   // to the very foot
ui::put(advice_, 0, ui::FOOT);                    // or: this part's foot on the tile's foot
```

## Type

| Role | Font |
|---|---|
| Hero, a number | `ui::fit`: `DIGITS_PAGE`, `DIGITS_LARGE`, `DIGITS_CARD`, `DIGITS`, `VALUE`, `HEADLINE` |
| Hero, a word | `VALUE`, `HEADLINE`; `TITLE` on the smallest cell |
| Name of the tile | `TITLE` in `INK` on a tall tile, `BODY` in `MUTED` on a flat one |
| Rows, captions on a page | `BODY_LARGE` |
| Quiet words | `BODY` in `MUTED` |

A unit stands **beside** its number ("48 min"). It goes **under** it in two cases: that line says more than the unit ("min until 17:00"), or
the number gets a step larger for it. Never both, and the same way in every size of one kind.

The digit fonts hold digits and `- . , :` alone (`DIGITS` also `° %`): put a currency or a unit in `ui::set_value`'s `unit`,
and `ui::fit` finds the largest that holds the number. A long dash (–) is not among them: it draws an empty box. While there is no value,
hide the number and let words say why, large, where the number stood. On a 10-inch page nothing is smaller than `BODY_LARGE`, the hours under a drawing neither.
