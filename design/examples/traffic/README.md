# Traffic

How long the drive to work takes now, and where it stands still: the road itself, with the queue on it in red.

## The idea

A bar or a map would say that there is traffic; a road with cars on it is the traffic (`design/data.md`, "The drawing only
this tile could have"). The road runs from home at the foot to work at the top and makes two bays, and the words stand in
them: the time over the road, the place of the queue under the very stretch it is about. Only what stands still has a colour.
The time is the one hero, and every size is a road of its own: four bends in a wide tile, two in a narrow one.

## What to copy

- `Road` in `road.h`: a line of straights and quarter bends from a list of corners, on which every place is one distance.
  For whatever goes from one end to another: a parcel, a run, a train, water through a pipe.
- `Road::drive` and `Road::stand`: the same small things with room between them, and bumper to bumper.
- `ToWork::tall` in `traffic.cpp`: a drawing through the whole tile, with the words in the bays it leaves.
- `ToWork::longest`: a sentence in three lengths, and the longest that fits.
- `ToWork::facts`: the same facts as columns on a wide page and as rows on a narrow one.

## Data

Made up: 47 minutes, 35 as usual, 6 km of queue at Vinkeveen. All of it is `Trip` at the top of `traffic.cpp`. `on_state` reads
the numbers from `data`, so a `fetch` in the manifest, from a service that knows your roads, can fill them in.

## Set up

1. Add the plugin to a screen in Tessera. The screen builds once.
2. In Layout, place the **To work** tile from the library's Plugins group. A taller tile shows where the queue is, and a page
   what the drive usually takes and what it takes when you leave later.
