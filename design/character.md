# A character of its own

We made thirty tiles with this guide and laid them side by side. Each was good. Together they were one tile, thirty times: a
bold name at the top left, a large word under it in the same letters, a thing at the right, a grey line on the foot, on white
or on peach. Nobody remembers the thirtieth.

That form (**the house form**) is right for a figure somebody reads all day: a temperature, a price, a sensor. For everything
else, choose a world first. It takes three decisions, and you write them down before you write code.

## 1. The world: where have you seen this before?

Do not ask what the data looks like. Ask: **which object in the world already says this, and how is that made?** A departure is
said by a board of flaps, a concert by a ticket, a day's costs by a till's receipt, a line of appointments by the map of a metro.
Such an object brings everything with it: its shape, its colours, its letters, its order. You only fill it in.

| World | What makes it that world | How it is drawn here | Good for |
|---|---|---|---|
| A board of flaps | dark plates in a grid, a seam through the middle, one letter each | rectangles, a line of the ground's colour, `BigWord` or labels per plate | departures, countdowns, who is next |
| A ticket, a boarding pass | paper, a row of holes, a stub with its own words, large and tiny type | a card's shape with bites taken out of it (`Mask::change`), narrow letters, a stub on its side | an event, a trip, a booking |
| A till's receipt | a narrow strip, letters of dots, sums to the right, a total | `Dots` with `Lamp::SQUARE` and `off` 0, a torn edge | costs, a day's list, energy |
| A board of lamps | black, one colour of light, the lamps that are off just seen | `Dots` | scores, departures, a price, a message |
| A pocket game | a small grey-green glass, thick pixels, a creature | `Dots::draw`, two or three pictures of it | habits, steps, a mood |
| An instrument | a cream or black face, a scale on an arc, a needle, one red part | `Pen::arc`, `Pen::line`, small numbers along the arc | speed, power, noise, pressure |
| A poster | one full colour, two or three plain shapes, type cut off by the edge | the whole card in a hue, `BigWord`, `cut()` | wind, a season, a film, a mood |
| A metro map | thick lines with round bends, white stops with a ring, names at an angle or beside | `Pen::line`, `Pen::disc` | a day's appointments, steps of a process, a route |
| A drawing by hand | uneven lines, a flower or a figure per person or day | strokes with a seeded wobble | sleep, moods, a family's week |
| A window | the whole card is glass with something living behind it | the scene from edge to edge, no card to be seen | an aquarium, a garden, a sky, a street |
| A printed page | columns, a rule, a large initial, a caption | narrow and wide cuts, lines of `theme::LINE` | news, a recipe, a fact of the day |
| A board game, a toy | tokens, squares, a path, beads | discs and squares in full colours | whose turn, chores, saving for something |
| A sign | enamel, a street name, a warning triangle, a road sign | one shape, two colours, wide letters | an alarm, a rule, a place |

Not in the table? Better. The table is what we thought of first, and so did everybody else.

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

- `BigWord::cut(0.62)`: narrow, tall letters, as on a poster or a ticket, their stems as heavy as they should be. `cut(1.3)`: wide and
  calm, as on a sign. A word that is as wide as the tile and still leaves height goes narrow and fills it (`words.cpp`).
- `BigWord::cut(1, true)`: a word on its side.
- `Dots` ([dots.h](recipes/components/recipes/dots.h)): letters of lamps or of pixels.
- One letter per plate, or letters far apart in capitals: a board, a sign.
- Very small beside very large, eight times and more, with nothing between them: print.

And colour is more than one hue on white:

- **The whole card in one full hue**, or a field of it: `Field` in [pen.h](recipes/components/recipes/pen.h). The strongest thing there is, and the
  easiest. It is `ui::pigment`, the same in both looks; `ui::hue` gets lighter at night, and white words drown in it. Every word on it lives in
  `field.room()` and takes `Field::ink(hue)`: white on red, blue, indigo, purple and pink, black on yellow, orange, green and teal. No quiet grey there: rank by size.
- **Two inks**, as a print has: one hue and black, on paper.
- **Black with one light.**
- **Paper**: a sheet with its own edge, lying on the card.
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
- **Light and dark.** Paper is a little darker at night; a board of lamps is black in both.

## Is it one of a kind?

Put your 2x2 beside these three: a white card with a line graph, a peach card with a word and a thing, a night sky. If somebody could
take it for one of them from three metres, go back to the first decision. Then ask a harder thing: **could this drawing be about
another subject?** When the answer is yes, it is decoration, and it has no character yet.
