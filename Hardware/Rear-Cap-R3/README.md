# M5Stack Dial rear cap · R3

This optional press-fit cover slides over the threads exposed behind the stand. Leave the orange retaining nut in place. The USB-C cable fits through the bottom notch.

![The engraved back and the four ribbed spring arms inside the cap](Preview.png)

## Check the fit first

1. Print the [full-height test ring](Grip-R3-Test.stl) in PLA. On a Bambu P1S, use a 0.4 mm nozzle, 0.20 mm layers, 3 walls, 4 top and bottom layers, 20% infill and 100% scale. Keep the flat back on the bed and the wide opening up. Turn off supports and brim.
2. Let the ring cool, clear the four slots and unplug the Dial. Align the notch with the USB-C port. Press the flared opening over the threads until the ring reaches the nut. Stop if it binds or the plastic turns white.
3. If the ring resists a light pull, print the [engraved cap](Grip-R3-Cap.stl) or [plain cap](Grip-R3-Plain.stl) with the same settings. Check that the cable seats fully.

R3 reduces the grip diameter from 41.7 to 40.4 mm and thickens the spring arms from 1.3 to 1.7 mm. The test ring and caps share the same grip geometry. The closed back can change the stiffness, so confirm the fit on your own Dial.

See [print notes and dimensions](PRINT-FIRST.txt), the [editable STEP model](CAD/Grip-R3-Cap.step) or the [CadQuery source](CAD/OverheadGrip.py). Run `python CAD/OverheadGrip.py` from this directory with CadQuery 2.8 installed to regenerate the models in `out/`.
