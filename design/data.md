# Which drawing for which data

Say the answer first, in words over the drawing: "Cheap until 16:00", "+4.2%". The drawing proves it. A drawing nobody can
name without a legend is the wrong one.

| The data | The drawing | Not |
|---|---|---|
| A value that moves over time: a price, a temperature, a tide | `ui::graph` | bars, dots on every point, an axis |
| An amount in each hour, day, month: rain, power, steps | `ui::bars`, `now` on this one | a line (an hour's rain is no point on a curve) |
| A price per hour somebody acts on | `ui::bars` in grey with `hues` and `now`: the cheap hours green, this hour ink, the others rest pale; the words say until when. Or the day as a clock (`scene.md`) | red, yellow and green bars |
| The least and the most of each day | `ui::level` with `from`, a row a day on one scale (temperatures: `range` with `Scale::COLD_TO_WARM`, so each degree has its own colour in every week, `week.cpp`); or `ui::bars` with `floors` | two lines |
| A share of something whole: a goal, a tank, a battery | `ui::ring` with the reading in it; `ui::level` in a cell | a pie |
| A reading on a scale everybody knows: UV, air quality, pollen | `ui::level` with `scale`; the word beside the number | a number alone |
| Steps on the way: a parcel, a wash | `ui::level` with `steps`, and the step's name as the hero | five icons with five names |
| Now, on an instrument: pressure, a frequency | `ui::tape` | a ring |
| A moment that comes: a train, a match, a bin | Type: how long still, as the hero; the rest as quiet rows | a clock drawing, a progress bar |
| A ranking: standings, a top five | Rows: place, name, value at the right edge; the person's own in the hue | a table with a head and lines |
| Several of the same: four coins, three sensors | The first as the hero with its drawing; the others rows: name, a small line of its own, the value at the right edge | Equal boxes beside each other, boxes in the card |
| A thing with a face: a film, an album, a team, a photo | `ui::picture`, as large as it goes | an icon |
| One number, nothing else | The number, huge, and a sentence | a card with an icon, a title and a box |

## The drawing only this tile could have

The table gives a good tile. A tile people ask about goes one step further: the data takes the shape of the thing itself, and
every part of that shape is still a value.

- The five sessions of a race weekend are the five lights over the start: one lights up for each that is over, and all five
  are red when the race begins.
- The moon is the moon, lit as far as it is tonight. The tide is water, standing as high as it stands now.
- The days until the holiday are the pages still on the calendar, the boxes still in the round of the postman.

How to find it and draw it: [scene.md](scene.md).

Test it: change the data, and the drawing changes with it. Cover the words, and somebody still guesses the subject. If only
the second is true it is a decoration, and it goes. If you find no such shape, take the table's; a plain line that is large
and true beats a clever one that needs a word of explanation.

## Drawing well

- **The scale is honest and says nothing.** Bars start at zero. A line runs from its lowest to its highest, and only a page
  names those two, at the points themselves (`ui::graph_point`) or as facts at the foot. No numbers along the side.
- **At most five words under a drawing** (0:00, 6:00, 12:00, 18:00, Now), quiet, the first at the left edge, the last at the right,
  the others in the middle of their bar (`ui::bar_span`).
- **This moment is marked and named once**: the graph's dot, the bar in full colour.
- **Nothing looks like nothing.** Every bar has a round foot, also one of zero: a dry hour then reads as a little rain. Where zero is the news
  (rain, use, sales) give those hours `Hue::GREY` in `BarsLook::hues`, so only what fell has the colour.
- **What is still to come is fainter** (`GraphLook::now`).
- **As many bars as can be told apart**: at least `ui::mm(2)` each. A cell shows the six hours around now, not 24 hairs.
- **A list's numbers share a right edge**, their units said once.
- **The news is the clearest part at every size.** What the drawing is there to say (the jam on the road, the rain in the hour) keeps
  its size when the tile gets smaller; the rest gives way. A small tile has a simpler drawing: fewer bends, fewer bars, one marker.
- **It keeps its shape.** A route, an arc or a wave squeezed into a high, narrow room becomes a needle. Give it the full width
  under the words instead, and let what stands on it (a plane, a sun) shrink with it.
- **The drawing is large or it is not there.** Under `ui::mm(5)` high a graph is a scratch. A wheel or a dial with a mark per hour needs
  about `ui::mm(25)` across; in a smaller tile the same numbers are bars over the full width. Another size may have another
  drawing, as long as its colours mean the same.

## Colour

**The dark face is for what gives light**: stars, a radar, the lamps over a start. `ui::set_card_color(CardColor::INSTRUMENT)`, and the
words and lines on it turn light by themselves. Beside white tiles it is the loudest thing on the page, so a price, a list or a
reading stays on the plain card, and never two dark tiles from one plugin.

One `Hue` for the drawing. Choose it for what the thing is (water blue, sun orange, growth green, night indigo) and keep it at
every size. A hue may change with the state (a price that falls: red), and then a word or a sign says the same (`-4.2%`): not
everybody sees the colour. `ui::set_card_color` colours the whole card for the one moment that asks for attention, and the
plain card is the rest of the year.
