# Cap

Print **one [cap](Grip-R3-Cap.stl)** for either [stand](../../START-HERE.md#print-the-stand-and-cap). Four spring arms grip the exposed threads behind the Dial’s orange retaining ring. The cap held securely on the original build.

![The airplane engraving on the outside and four spring arms inside the cap](Preview.png)

## Print the cap

Use PLA in Bambu Studio. For a Bambu Lab P1S with a 0.4 mm nozzle, start with **100% scale**, 0.20 mm layers, 3 wall loops, 4 top and bottom layers and 20% infill. Leave supports and brim off. Place the engraved airplane against the bed with the open side up.

## Fit it to the stand

1. Let the cap cool. Clear any loose strands from the four slots so the arms can flex.
2. Unplug USB. [Mount the Dial in the stand](../../START-HERE.md#mount-the-dial) and hand-tighten the original orange retaining ring. The ring holds the Dial in place. Leave it installed.
3. Line up the 16 mm notch with the USB-C socket. Support the stand and press evenly on the cap’s rim, open side first, until it reaches the retaining ring.
4. Give the cap a gentle pull. It should stay seated. Reconnect USB-C and check that the plug seats fully, the front dial turns freely and the screen clicks.

If the cap binds or the PLA turns white, stop pressing. Check the notch alignment, clear the spring slots and confirm the model was sliced at 100%. If it slips off, check that the teeth printed cleanly and the retaining ring is fully seated.

[Dimensions and print settings](PRINT-FIRST.txt) · [STEP model](CAD/Grip-R3-Cap.step) · [CadQuery source](CAD/OverheadGrip.py)

To regenerate the cap, install CadQuery 2.8 and run `python CAD/OverheadGrip.py` from this folder. It writes the STL and STEP files to `out/`.
