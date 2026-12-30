# The thing itself

A graph on a white card is a good tile, and for a price, an alarm, a machine or anything somebody has to read or set it is usually the
best one: figures and controls, beautiful in their function ([character.md](character.md), "The tone"). This page is for the other kind,
the subject somebody smiles at or looks up to. Those tiles **are** what they are about. The sky tile is no card with facts about the
night. It is the night, with the moon lit as it is tonight, and one word: Clear.

Is yours of that kind? Then try this before you choose a chart. It takes four steps.

1. **Name the thing.** Not the data, the thing in the world: not "tide height" but the sea against a wall; not "flight status"
   but a plane between two coasts; not "electricity price" but the day, as a clock.
2. **Find what the data changes about it.** How far it is lit, how high it stands, where it is, how full, how many are left, which
   part is another colour. One or two things. If nothing about it changes, it is a decoration: take a chart.
3. **Say the answer in one or two words**, very large: "Clear", "12 cents", "16:05". The thing shows it, the word says it.
4. **Take away everything else.** No label at what everybody recognises. A quiet line or two for when and until when.

## Things and what moves them

To start from, not to choose from. Each has been drawn, or can be, with the parts there are.

| About | The thing | What the data does to it | The word |
|---|---|---|---|
| The night sky | the moon and the stars | the lit part; a star per hour, as bright as the hour is clear | Clear |
| The way to work | the road, home to work | the jam: that stretch in red, its cars close together | 47 min |
| A flight | the arc from coast to coast | where the plane is; the part behind it stronger | 16:05 |
| Power prices | the day as a clock, a stroke per hour | cheap hours green, this hour in ink | 12 cents |
| The tide | water against a wall | how high it stands, and a mark where it will come to | Rising |
| A race | the outline of the circuit, the five lights | sectors driven, lights on | Sunday 15:00 |
| Solar panels | the sun's path over the house | where it is on its path, how thick the path was at each hour | 3.2 kW |
| A parcel | the street, your door at the end | how many doors still to go | 6 stops |
| A plant | the pot, seen from the side | how high the water stands in the soil | Thirsty |
| A pool, a bath, a tank | the water in it | its height, its hue from cold to warm | 24 degrees |
| How long until something nice | the glass that fills | how high it stands between the hours on its side | 48 min |
| Coffee, bread, a wash | the cup, the loaf, the drum | how full, how brown, how far round | 4 min |
| The wind | long strokes over the tile | their direction and their number | Strong |
| Noise, music | the wave | its height per moment | Quiet |
| A match | the pitch, or the two shirts | the score as the hero, the minute along the touchline | 2 - 1 |
| Days until something | the pages, the candles, the beads | one less each day | 12 days |
| Snow, sea, sand | a cut through it | how thick each layer is | 85 cm |
| A person's training | the week as seven columns, the hill they ran | their height, the hill's own profile | 32 km |
| A word, a name | the letters | nothing: they are the picture, as wide as the tile | gloaming |
| A quote | the one word it turns on, very large in its place in the sentence; the rest small around it | the card's soft colour, another each day | Hope |

## Drawing a thing so it looks real

- **One round thing, the rest flat.** Only the thing the tile is about may have depth ([character.md](character.md), "What never changes").
- **One light, from one side.** A ball is a ball by its edge of shadow. One gradient over the whole thing does more than ten details.
- **Many parts in one mask: tones and gaps.** Leaves, feathers, scales: each its own strength of one ink (the front ones full, the back ones
  half), with a gap of a pixel or two between them. That reads as depth, costs one mask and follows both looks.
- **The thing stays where it is.** In every state of one tile it has the same size and place; only what it does changes (sits up, slumps, lies
  on the desk). Fit the words of the longest state first, on two lines if need be, and give the thing what is left in all of them. A drawing
  that shrinks because a word is longer jumps on the wall.
- **Let the thing carry the time.** The best scenes need no word: a tomato ripens, a glass fills, a back bends. Draw the first moment, the last
  and one between, and put all three in `preview.yaml`.
- **Stars, drops, bubbles and flakes keep off the words**, by `ui::mm(2)`: a star behind a line reads as its full stop.
- **A level has one reading point.** Beer with foam, water with waves, sand with a hill: decide which edge tells the value (the top of the
  foam), and put the scale, its marks and the value on that one edge. Else the drawing contradicts its own scale.
- **A silhouette is cut out, not laid over.** A dark cat before the moon is the moon with the cat's shape taken away (`Mask::change`): one
  mask, one colour, and the ground shows through in both looks.
- **A thing that lies on the tile has one soft shadow, in its own mask**, away from the light, which reaches 0 well before the mask ends:
  a mask is a rectangle, and a shadow cut off by it shows as a straight edge beside a round thing.
- **No letter touches the thing.** Work out the words first and give the thing the room that is left, at every size. One drawing over the whole
  tile is one object to the bench, so it cannot tell you that a number stands on your cup: you find that by looking.
- **Know it before you draw it.** The moon's seas are where they are; Orion's stars have their own places and their own sizes; a circuit
  has its own outline. Look the shape up and put its numbers in the code. A shape somebody recognises is worth ten that are
  "a bit like it"; a wrong one is worse than a circle.
- **Two or three tones of one hue on a calm ground.** No outline around it, no cartoon, no icon made large.
- **Large, and it may touch the room's edge.** At least half the tile, more on a page. On a cell it is still the same thing, smaller and
  with fewer details, never another picture.
- **Detail only where it can be seen.** Under `ui::mm(12)` leave out what is finer than two pixels.
- **What is drawn is exact.** When a thing measures time or an amount, the edge people read it by (the top of the foam, the water, the
  shadow's border) stands at this value on its scale, and reaches the mark at the very moment it is true.
- **Give the great moment its own picture.** What it was all about (beer o'clock, the goal, the plane overhead, the wash that is done) may
  colour the whole card and let the thing do what it does then: the foam runs over. One word: "Now". The rest of the day stays calm.
- **Same things stand still.** A seed gives the stars the same places at every paint. What moves, moves because the data did.
- **Keep the letters free.** Leave out a star behind a word, and end a line before it reaches one.
- **The right card.** What gives light in the dark stands on `CardColor::INSTRUMENT`. Something warm or cheerful may have a soft card of its own
  (`CardColor::ORANGE`, `GREEN`, `BLUE`) when the tile is one picture, as a poster is. Everything else stays on the plain card.

## How it is made

Copy [recipes/components/recipes/pen.h](recipes/components/recipes/pen.h) and `letters.h` beside it into your plugin: `Drawing` (discs, strokes, arcs), `Mask` (soft shades,
pixel by pixel), `Strips` (a flat shape by the same `shade(x, y)`, in a fifth of the memory) and `BigWord` (a word larger than the largest font; a number has its own digits up to a page's height, with `ui::value` and `ui::fit`, and
needs this only where their steps leave it small, as in the ring of `gauge.cpp`). A `BigWord` is drawn from the outlines of the
screen's own letters, sharp at any size, so on a page let it be as large as its room. `sky.cpp` beside it uses them at every size.

One object paints everything, so it costs the screen no more than a label: a room with a handler of `LV_EVENT_DRAW_MAIN`, and in it
discs, strokes and arcs in whole pixels. What has soft shades (a moon, a cloud, water) is worked out pixel by pixel **once**, in
`create()`, as how much of one colour each pixel takes; then a change between light and dark is only another colour. Never work a
picture out in `on_tick`. A board without PSRAM (the CYD) has 16 KB for all
the masks of a plugin together, 128 by 128 pixels: Wi-Fi lives in the same memory. `pen.h` refuses what goes past it, so there a thing
has one mask, its largest soft shape, and the rest of it is discs, strokes and columns of plain colour, which cost nothing.
Such columns shade an upright round thing (a glass, a mug, a pot, a trunk): fill it in strips of a few pixels, each a little darker
towards the sides, with one light strip where the light falls.
There, three things keep a part from going missing:
**the thing's mask is made first**, of at most three quarters of it, before `BigWord::fit`, which takes what is left (beside a round thing of 96 pixels a word of three letters is 50 high there, beside one of 101 no more than a label); **its size never comes from what is left**
(`Mask::left()` differs with every other tile on the page); and **it has a plain form** for when its mask was not made (`Mask::made()`):
`sky.cpp` paints the same moon in rows, without its craters.
A headline of two lines is one thing: when one line's mask is not made, both go plain in one font, or a large "stand" stands over a
tiny "up". `ui::card_color()` answers in the tile's own calls and not
while the glass is drawn: read it in `create()` and `on_theme()` and keep it. A mask is no part of the manifest's `memory`,
which counts what LVGL's objects cost. Look at the CYD's pictures for a part that is missing. Do not let LVGL stretch or turn a mask to save memory (`scale_x`,
`rotation`): one of this kind comes out as noise. A soft glow round a disc is a few rings of `Pen`'s arcs, each a little fainter. Never keep or make a buffer of your own there without a check for `nullptr`: a
`tessera::List` that finds no memory restarts the screen.

What a drawing costs is its pixels times the sums for each: a thing of 600 by 600 pixels with sines and roots takes half a second and
more on the chip, and nothing else is drawn meanwhile. Fill a large soft thing (a moon, a cup, a hill) with `Mask::soft` in place of
`Mask::fill`: it works out every fourth pixel and only the edges and the texture whole, three to four times as fast, and nobody sees it. A
line or a dot under five pixels may break up in it: whiskers go over it with `Mask::change` or a `Pen`. Work a drawing out once, when what it
shows changes, never on a tick. Share one mask between things
of the same size.

When the thing itself moves (a station over the Earth, a boat, the hand of a clock), keep the large part still in its mask and let only a
small one travel, painted by `Pen` or `Strips` at its new place: that costs nothing. When the large part has to turn too, work it out
again only once its move can be seen, a millimetre, and never more often than once in a few minutes.

A scene may run on to the card's edge: `Drawing::over_card()` lays it over the margin too, and gives the place of the words' room and
the radius of the card's corners. Only the ground does (a night, water, a hill); every word, number and the thing's own face keep to the room. A tile, its window and its popup share the CYD's 16 KB: the window draws the plain form there.

A word or a shape in the hue of its own soft card (blue on `CardColor` blue) is weak. Mix a quarter of ink in it, which reads in both looks:
`lv_color_mix(ui::color(theme::INK), ui::hue(hue), 56)`.

On the dark look the thing keeps its own colours: a tomato is as red at night. Take them from `ui::pigment`, which is the same in both
looks, and mix its light and its shadow from there. `ui::hue` is lifted on the dark look, which is right for a line, a ring or a word and
makes a thing look as if it stood behind glass.

## When you were given one sentence

"Make a plugin for my plants" is enough. Do not ask what it should look like; that is your work. Choose the question somebody has in
the hall with their coat on, the thing, the word, all five sizes, and an example answer that looks like a real one. Make it for the
person who will never open the settings. Ask only what you cannot know: which service, which account.
