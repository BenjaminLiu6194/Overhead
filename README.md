# Overhead

**A desktop flight radar for the M5Stack Dial v1.1**

Hear a plane outside? Turn the ring to zoom in, tap the aircraft to identify it, or look back at the flights that passed nearby.

Christmas gift for the GOAT and my friend Ethan Chu, also known as Avgeek Ethan.

| I want to… | Start here |
| --- | --- |
| Build my own | [Parts, Arduino setup, first upload, Wi-Fi and assembly](START-HERE.md) |
| Understand the design | [How the Dial, flight data, route checks and printed parts work](HOW-IT-WORKS.md) |

## What to print

Print **one stand and one rear cap**. Both stands have the same opening and use the Dial’s original retaining ring. The extra-firm cap has eight small teeth that grip the exposed threads. This design held securely on the original build.

| Plain stand | LOOK UP stand | Required rear cap |
| :---: | :---: | :---: |
| <img src="Hardware/Stand-v2/Plain-Preview.png" height="170" alt="Plain stand with the Dial installed"> | <img src="Hardware/Stand-v2/Look-Up-Preview.png" height="170" alt="Stand with LOOK UP recessed in the front"> | <img src="Hardware/Rear-Cap-R3/Preview.png" width="250" alt="Outside and inside of the same toothed rear cap"> |
| [Plain STL](Hardware/Stand-v2/Overhead-Plain-v2.stl) | [LOOK UP STL](Hardware/Stand-v2/Overhead-Look-Up-v2.stl) | [Extra-firm R3 STL](Hardware/Rear-Cap-R3/Grip-R3-Cap.stl) |

[Printer and PLA recommendations](START-HERE.md#bill-of-materials) · [Print settings and assembly](START-HERE.md#8-print-and-assemble)

## How it works in brief

The Dial gets nearby aircraft positions from [adsb.fi](https://adsb.fi/) over Wi-Fi. It draws the radar and aircraft profiles locally. Open a flight card and it checks possible routes against the plane’s position and movement. Airport pairs are estimates.

The first upload runs an offline demo. For live use, set your Wi-Fi and map center once in the sketch. The Dial can then run from USB power without a computer or a separate server.

[Controls](START-HERE.md#test-the-controls) · [Destination lookup](HOW-IT-WORKS.md#how-the-destination-is-chosen) · [Aircraft catalog](AIRCRAFT.md)

For personal, non-commercial plane spotting only. Never use this display for navigation or safety decisions.
