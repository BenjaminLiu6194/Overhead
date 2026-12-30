# Overhead

**V4 · A desktop flight radar for the M5Stack Dial v1.1**

Hear a plane outside? Turn the ring to zoom in, tap the aircraft to identify it, or look back at the flights that passed nearby.

Christmas gift for the GOAT and my friend Ethan Chu, also known as Avgeek Ethan.

| I want to… | Start here |
| --- | --- |
| Build my own | [Parts, Arduino setup, first upload, Wi-Fi and assembly](START-HERE.md) |
| Understand the design | [How the Dial, flight data, route checks and printed parts work](HOW-IT-WORKS.md) |

<p align="center">
  <img src="Hardware/Stand-v2/Look-Up-Preview.png" width="250" alt="Overhead on the charcoal LOOK UP desk stand with the orange Dial facing forward">
  <br>
  <em>LOOK UP stand with an illustrative radar screen</em>
</p>

## How it works in brief

The Dial gets nearby aircraft positions from [adsb.fi](https://adsb.fi/) over Wi-Fi. It draws the radar and aircraft profiles locally. Open a flight card and it checks possible routes against the plane’s position and movement. Airport pairs are estimates.

The first upload runs an offline demo. For live use, set your Wi-Fi and map center once in the sketch. The Dial can then run from USB power without a computer or a separate server.

[Controls](START-HERE.md#test-the-controls) · [Print the stand](START-HERE.md#print-the-stand) · [Destination lookup](HOW-IT-WORKS.md#how-the-destination-is-chosen) · [Aircraft catalog](AIRCRAFT.md)

For personal, non-commercial plane spotting only. Never use this display for navigation or safety decisions.
