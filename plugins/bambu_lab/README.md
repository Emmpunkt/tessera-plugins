# Bambu Lab

Your Bambu Lab printer on the wall: the thing you are printing stands there in 3D, built up to the layer the printer is at. That layer
glows, and what is still to come is glass.

- **How far and when.** The share that is done, the time it is ready, and how long that still takes.
- **The figures.** Layer, nozzle and bed with the temperature they go to, and on a page the last hour of both.
- **The filament.** Every spool in the AMS in its own colour, with what is left when the AMS knows it, and the humidity in there.
- **When it stops, it says why**: the filament ran out, the cover is open, the first layer failed, and what helps.
- **The keys**, where Home Assistant may control the printer: pause and resume, the speed, the light, and stop, which asks a second time.

A tap on a small tile opens the window with everything in it.

## Set up

1. Install the [Bambu Lab integration](https://github.com/greghesp/ha-bambulab) in Home Assistant (through HACS) and add your printer.
2. Add this plugin to a screen in the Tessera app, and let the screen update.
3. Put the tile on a page and choose the **cover image** of your printer as its entity.
4. Under **Fill from a device** choose your printer. It fills in every sensor, the light, the keys and the spools of the AMS.

## The model in 3D

The model is made from the two pictures your slicer puts in every print: the one you see on the printer, and the plate from above. From
those two Tessera works out how high every part stands. It needs no camera and no internet.

- Bambu Studio and OrcaSlicer both make these pictures. A print without the picture from above is filled from the foot up along a level line.
- It is a drawing from two pictures, not the file itself: a hollow part can look filled at the layer it is at.
- The model follows the layer and not the percentage, because the first layers take longer than the others.
- The CYD and other screens that show no pictures have a line that fills instead.

## The keys are missing

Since Bambu Lab's firmware of early 2025 a printer that is connected to the cloud lets Home Assistant read everything but control only the
light. Then there are no keys for pause, resume, stop and speed, and the tile shows none. Everything else works.

The keys come back with LAN Mode and **Developer LAN Mode** on in the printer's settings, and then the Bambu Handy app no longer reaches the
printer. The [integration's page](https://github.com/greghesp/ha-bambulab#bambu-lab-firmware-and-authorization) has more about it.

You can leave **Stop** empty in the tile's settings: then nobody can stop a print from that screen.
