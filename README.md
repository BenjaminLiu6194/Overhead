# Overhead

**A desktop flight radar for the M5Stack Dial v1.1**

Hear a plane outside? Turn the ring to zoom in, tap the aircraft to identify it, or look back at the flights that passed nearby.

Christmas gift for the GOAT and my friend Ethan Chu, also known as [Avgeek Ethan](https://www.youtube.com/@AvgeekEthan/shorts).

| I want to… | Start here |
| --- | --- |
| Build my own | [Build instructions](START-HERE.md) |
| Understand the design | [Feature documentation](HOW-IT-WORKS.md) |

<p align="center">
  <img src="Hardware/Stand-v2/Plain-Preview.png" width="260" alt="Overhead flight radar on the plain desk stand">
</p>

## How it works

Overhead gets nearby aircraft positions from [adsb.fi](https://adsb.fi/) over Wi-Fi and draws the radar on the Dial. Tap a plane to see its model and estimated route. The Dial checks possible destinations against the aircraft’s position and movement.

The offline demo works without Wi-Fi. Once configured for live traffic, the Dial runs on USB power without a computer or a separate server.

For personal, non-commercial plane spotting only. Never use this display for navigation or safety decisions.
