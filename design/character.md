# A character of its own

We made thirty tiles with this guide and laid them side by side. Each was good. Together they were one tile, thirty times: a
bold name at the top left, a large word under it in the same letters, a thing at the right, a grey line on the foot, on white
or on peach. Nobody remembers the thirtieth.

That form (**the house form**) is right for a figure somebody reads all day: a temperature, a price, a sensor. For everything
else, choose a world first. It takes three decisions after one question, and you write them down before you write code.

## 0. The tone: who hangs this on the wall?

Before any world: who asks for this plugin, and what do they check on it? A charming drawing on a serious thing is as wrong as a dry
table about a cat. We drew a 3D printer as a toy boat that grew layer by layer. It was lovely, and it was childish: whoever owns a
printer wants its temperatures, its layers and the time it is done.

**Apple first.** Before you draw, ask: how would Apple make this, as a widget and as an app? Its alarm clock has no moon and no pillow. It has
the time, large and thin, a switch, the days, and wheels that feel right. That is beauty *in* the function: one thing large, exact
spacing, letters in few sizes, one colour that means "on", nothing to explain. This is where every plugin begins. Name the app nearest to yours
(Clock, Weather, Fitness, Home, Stocks, Batteries, Calendar, Maps) and what it puts first, what it leaves out, and where its control is. Take its
order and its calm, never its picture: the letters, icons and colours are Tessera's.

**The illustration takes over only when the subject is meant to be fun**, when all three are true: nobody has to work it in a hurry or half
asleep; a wrong reading costs nothing; and people would smile at the subject itself (a plant, a beer, the cat, coffee, a break from
your desk). Then go all the way ([scene.md](scene.md)): a scene that fills the tile, not a small joke beside a form. Between the two lies
nothing good: a serious tile with a funny drawing in its corner is neither.

| Whoever wants it | Tone | What it is made of | For instance |
|---|---|---|---|
| **smiles at it** | a character, a scene, a joke in the right moment | the thing itself, full colour, few figures | a plant, a pet, coffee, beer, a habit |
| **works it, and just wants it to work** | none of its own: the look of every other Tessera tile | an icon in a disc, a name, a line, its control | a valve, a fan, a lock, any device beside the others |
| **sets it** | function first: the value huge, what it means right under it, the control on the value itself | large digits that are a wheel or a dial, a real switch, days or steps as keys, no scene | an alarm clock, a timer, a desk's height, a charge limit, a heat |
| **owns it and follows it** | an instrument: calm, exact, dense but ranked | the plain card, one hue for "at work", real figures lined up, a course over time, a real picture of what it makes | a 3D printer, a car on its charger, solar panels, a server, a heat pump |

**Something you set is a tool, not a picture.** We drew an alarm clock as a night with a sun that a finger lifts. Everybody smiled, and then
wanted to set seven o'clock and see how long was left to sleep. So for the third kind: what is the value, how long or how much is
left, and can a finger change it here, in one movement, to the exact number? The beauty is in the digits, the spacing and how the control
answers. A drawing may only stand there when it *is* the control (a ring that turns) or a figure (the time still to go).

For the fourth: list the five figures its owner looks up in the maker's own app, and in which order. They are on the tile, in that order, as
far as the size holds them: the first is the hero, a pair (now and target) reads as a pair, each has its unit. A drawing earns its place
by carrying a figure: a course, a share, a real picture that comes from the device. **Never draw something that is not true**: a boat
while it prints a bracket, a car of another colour. Money, health, safety and machines are never cute.

When in doubt between the first and another, it is the other: nobody was ever ashamed of a tile that knew too much and stayed calm.

## 1. The world: where have you seen this before?

Do not ask what the data looks like. Ask: **which object in the world already says this, and how is that made?** A departure is
said by a board, a free room by the light under its door, a night's sleep by Zs, a line of appointments by the map of a metro.
Such an object brings its order and its shape with it. You draw it in Tessera's own hand.

| World | What makes it that world | How it is drawn here | Good for |
|---|---|---|---|
| A board of flaps | dark plates in a grid, a seam through the middle, one letter each | rectangles, a line of the ground's colour, `BigWord` or labels per plate | departures, countdowns, who is next |
| A ticket, a boarding pass | a stub with its own words behind a row of holes, one large fact | a card's shape with bites taken out of it (`Mask::change`), the stub in a second colour | an event, a trip, a booking |
| A till's receipt | a strip that grows with every line, sums to the right, a total | a white strip on a colour, the screen's own letters | costs, a day's list, energy |
| A board of lamps | black, one colour of light, the lamps that are off just seen | `Dots` | scores, departures, a price, a message |
| A pocket game | a small grey-green glass, thick pixels, a creature | `Dots::draw`, two or three pictures of it | habits, steps, a mood |
| An instrument | a quiet face, a scale on an arc, a needle, one part in colour | `Pen::arc`, `Pen::line`, small numbers along the arc | speed, power, noise, pressure |
| A poster | one full colour, two or three plain shapes, type cut off by the edge | the whole card in a hue, `BigWord`, `cut()` | wind, a season, a film, a mood |
| A metro map | thick lines with round bends, white stops with a ring, names at an angle or beside | `Pen::line`, `Pen::disc` | a day's appointments, steps of a process, a route |
| A drawing by hand | uneven lines, a flower or a figure per person or day | strokes with a seeded wobble | sleep, moods, a family's week |
| A window | the whole card is glass with something living behind it | the scene from edge to edge, no card to be seen | an aquarium, a garden, a sky, a street |
| A page of a magazine | columns, a rule, one large word, a caption | sizes far apart, lines of `theme::LINE` | news, a recipe, a fact of the day |
| A board game, a toy | tokens, squares, a path, beads | discs and squares in full colours | whose turn, chores, saving for something |
| A sign | a warning triangle, a road sign, an arrow | one shape, two colours, wide letters | an alarm, a rule, a place |

Not in the table? Better. The table is what we thought of first, and so did everybody else.

**Take the idea of the object, not its period.** This is where a tile falls out of the house. We made the dishes as a boxing poster
(black and yellow, squeezed capitals from edge to edge) and a concert as a score on dark red. Both were beautiful, and both had to go:
on a page they looked like a poster somebody had hung between the tiles. A bathroom that says "Free" in the light through its door is
just as different, and it belongs, because it is drawn as Tessera draws. What stays Tessera's, whatever the world:

- **The letters as they are.** One word large, in its own proportions, in sentence case, the rest quiet. Capitals only where the word is
  part of the scene ("FREE" on the floor), never a headline that shouts, and squeezed letters only a little.
- **Flat, fresh colours of `Hue`**, or a soft ground. No sepia, no cream paper, no wine red, no black with yellow: nothing that says a year.
- **Air.** At least a third of the card is empty, and nothing but a ground or a scene touches the edge.
- **Drawn today**: simple shapes, round ends, no ornament, frame, stamp, dotted border or old print.

The test: lay your 2x2 on a page between a weather tile, a light and a clock. It may be the one you look at first. It may not look
as if it came from another app.

**Three moves that made the best ones.** After choosing the world, try all three on it:

- **Let the word be the thing.** Not a picture with a word beside it: the word itself does what it says. A family's night is
  written in Zs: each Z is somebody, as wide as the hours slept, with a zigzag more for every time awake. No axis, no legend, and
  the night is read in a second.
- **Let the word lie in the scene.** "Free" does not stand over a drawing of a door; it lies on the floor in the light that falls
  through the open door. When the door shuts, the light goes, and "Taken" glows in the dark.
- **Let the state change the scene, not a badge.** The best before date of the air is a packet that a pair of scissors cuts open,
  as far as the time has run. After twenty minutes of "Taken" a cat sits down at the door. One such turn, for the moment that
  matters, and only then: that is the detail people tell each other about.

## 2. The composition: not the first one

Draw three with a pencil (in words, in your notes), each from another row. The house form may be one of them only when you
can say why this tile needs it.

- **Full**: the thing is the whole card, edge to edge; the words lie in a quiet part of it.
- **Cut off**: a letter, a number or a shape so large that the card's edge cuts it (never so that it cannot be read).
- **Centred**: one thing in the middle, equal room round it, a line under it. A medal, a sign, a dial.
- **Edge**: the words run along an edge, or stand on their side (`BigWord::cut(1, true)`), and the rest is free.
- **Grid**: everything is the same size, and only what is lit differs.
- **Band**: one line from left to right carries everything, with words over and under it.
- **Pile**: things lie on each other from the foot up, one for each.
- **Split**: two fields, hard against each other, each with its own colour (the recipe `next.cpp`).
- **The house form**: name, hero, thing at the right, a quiet line.

**The name may go.** A board with "Rotterdam C 14:32 platform 4" needs no "Trains" over it. Keep it only when a guest would not know.

## 3. Letters and colour: two things that change everything

There is one typeface on a screen, and it can still speak in very different voices:

- `BigWord::cut(0.8)`: a little narrower and taller, for a word that is as wide as the tile and still leaves height (`words.cpp`); under 0.75
  it is a poster's letter and no longer the screen's. `cut(1.3)`: wide and calm, as on a sign.
- `BigWord::cut(1, true)`: a word on its side.
- `Dots` ([dots.h](recipes/components/recipes/dots.h)): letters of lamps or of pixels.
- One letter per plate, or letters far apart in capitals: a board, a sign.
- Very small beside very large, eight times and more, with nothing between them: print.

And colour is more than one hue on white:

- **The whole card in one full hue**, or a field of it: `Field` in [pen.h](recipes/components/recipes/pen.h). The strongest thing there is, and the
  easiest. It is `ui::pigment`, the same in both looks; `ui::hue` gets lighter at night, and white words drown in it. Every word on it lives in
  `field.room()` and takes `Field::ink(hue)`: white on red, blue, indigo, purple and pink, black on yellow, orange, green and teal. No quiet grey there: rank by size.
- **Two inks**: one hue and black, on the card's own ground.
- **Black with one light.**
- **Several full colours**, each with one meaning a child would get (a person, a line, a bin). Then nothing else has colour.

Peach, soft blue and white cards are the colours of the first thirty. Have a reason to be the thirty-first.

## What never changes

A home is no fairground. Ten tiles with ten characters hang on one page, and it has to stay calm:

- **One idea per tile**, and no second joke. Take the object's order, not its dirt: no wood grain, leather, screws, gloss or grime.
- **One thing with depth, the rest flat.** One object on a tile may be round: light from one side, an edge of shadow, a soft shadow
  under it. The moon, the cup, the ball. Everything else is flat: words, marks, lines, grounds, the other things. Two round things
  fight, and a flat tile without any is just as good. A key, a card or a letter never gets depth.
- **Read at two metres in one second.** The object serves the answer. If the flaps make the time harder to read, the flaps go.
- **The card's own shape and margin.** A full colour or a scene runs to the card's edge (`Drawing::over_card`); every word stays in the room.
  When the world takes a bite out of the card (teeth, a torn edge, a stub, a frame, a creature along the side), the room for words begins
  behind that bite, with the same margin again. Teeth through a line of text is the first fault everybody sees.
- **A letter stays that letter.** Widened, squeezed, slanted or lying down: a Z wider than it is high is an N, and the idea is gone.
  Turn the row into two by two before you bend a letter past reading.
- **What the bench reads is true.** It looks for the ground under a word in its parents. A word on something you drew gets a parent of its
  own in that colour (as `Field::room()` is), so that "too faint" means too faint.
- **The words' sizes and inks** of [layout.md](layout.md), the least sizes too. Small print that says something is never smaller than `Font::BODY`.
- **Still.** Nothing moves, blinks or flips by itself.
- **Every size.** On a CYD's cell the world is one part of it: one flap, the stub, the needle. It must still be that world.
- **Light and dark.** A full colour stays itself; a board of lamps is black in both.

## Is it one of a kind?

First the other side: **does it belong?** (the test under the table). Then put your 2x2 beside these three: a white card with a line graph, a peach card with a word and a thing, a night sky. If somebody could
take it for one of them from three metres, go back to the first decision. Then ask a harder thing: **could this drawing be about
another subject?** When the answer is yes, it is decoration, and it has no character yet.
