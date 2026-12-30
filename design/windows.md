# Detail windows and popups

A tile answers in a second. A window is for the person who walked up to the glass and touched it: they stand at arm's length,
have ten seconds, and want the next question answered. It is the same design, one step closer, never a dump of all the fields.

**No window that says less than its tile.** Write down the question it answers which the tile does not. If there is none, a tap does something
better: the next quote, the other unit, one more cup. In a state with one sentence ("Season break", "No parcels") it opens nothing.

## A card: the window a tap opens (`tessera::Card`)

Tessera draws the top bar (the back key, the title) and gives you the room under it, `context.width` by `context.height`,
margins already off. On glass wider than a hand (a 10-inch) that room is one hand wide, in the middle.

**It starts where the tile stopped.** The hero of the tile is the hero of the card, larger, in the same hue and with the
same kind of drawing, so a person sees that this is the tile opened. The title in the bar is the name: do not say it again
under it.

The recipe is [recipes/components/recipes/window.cpp](recipes/components/recipes/window.cpp). One column, from the top:

```
(‹)          Bitcoin                     the bar, Tessera's
$66,214                                  hero: DIGITS or larger
+4.2% today                              one line that explains it, BODY_LARGE
        ____/\_/•
  _/\__/                                 the drawing: 40 to 50 % of the room, full width
18:00     0:00     6:00     Now
[ Day ][ Week ][ Year ]                  at most one row of choices, if there is a choice
Low          High          Opened        at most four facts, on equal columns, on the foot
60,702       66,418        63,545
```

- **Three groups at most**: the answer, the drawing, the facts (or the list, or the keys). `ui::mm(5)` between groups,
  `ui::mm(2)` inside one.
- **Lying glass that is low** (`context.width * 2 > context.height * 3`) takes two columns: the answer and the facts at the left,
  the drawing at the right, `ui::mm(6)` apart. Do not squeeze the stack.
- **It fits.** A card is read, not scrolled. A list that is longer than the room shows whole rows and goes on with a page
  (`on_back` goes a step back), or takes `ui::scroller` when it really is a text to read.
- **Rows of a list** are at least `ui::mm(9)` high when a tap does something, `ui::mm(7)` when not. Words on the left edge,
  the value on the right edge, a hairline between, none above the first and none under the last.
- **Never a box per fact.** Tiles inside a window are the commonest way to make it cheap. Columns and distance do it.

### Keys

- A key is at least `ui::mm(9)` high, better 11, with `ui::takes_taps`, and `ui::mm(2)` from the next.
- Make it with `Key` from [key.h](recipes/components/recipes/key.h): air to its ends and an ink that reads, whatever the word and the ground.
- **One key is the main one**: a filled block in the hue or `theme::ACCENT`, its words on it. The others are quiet:
  `theme::TRACK` with words in `theme::INK`. Two loud keys are none.
- Its words are what it does: "Start", "Skip this one". Not "OK", not "Submit".
- Keys stand at the foot, where the thumb is, the main one at the right or alone over the full width.
- A choice of two to four is one track (a block in `theme::TRACK`, fully round) with the chosen one a block in `theme::CARD` in it;
  not separate keys.

## A popup: something happens now (`tessera::Popup`)

A popup takes the room of whatever somebody was doing. It has **one message, one drawing, at most two keys**, and it is gone
by itself.

The recipe is [recipes/components/recipes/popup.cpp](recipes/components/recipes/popup.cpp).

```
(icon)                               (x)     a badge as large as the close key, on its line
Laundry is done                              HEADLINE
Started at 13:10, took 1 h 42 min            BODY_LARGE, MUTED, two lines at most
[        Remind me in 15 min         ]       one key, if there is something to do
```

- The badge at the top left is `context.key` large; the words start under it, not beside it, unless the message is one line.
- The card is as high as its parts: leave nothing empty, and hide a part (`ui::show(part, false)`) instead of leaving its hole.
- Words that come one by one (an answer of an assistant) grow downwards from a fixed top: nothing above them moves.
- Motion only says that something lives: one part, slow, small, and still when its moment is over.

## The whole page, and a screensaver

**A tile that takes the page over** (`context.backdrop`): the drawing runs to the glass's edges, the words stay in the tile's
room. One large thing in the middle or on the horizon, words in one or two corners on the margins, nothing in between.
Every word must be readable on the drawing: keep the drawing quiet there (dark, even), never a white haze or a box behind the
words.

**A screensaver** is seen from across the room, in the dark, all night. One thing, very large (the time, the cover, the
photo), one quiet line beside it, the rest black. Nothing brighter than it must be; nothing that moves more than once a second.

**A top bar item** is an icon and at most two short words or a number. It is there when it has something to say.
