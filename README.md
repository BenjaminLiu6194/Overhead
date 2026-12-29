# Overhead

A desktop flight radar for the M5Stack Dial v1.1. Turn the ring to zoom, tap an aircraft to see its profile and flight details, or press the screen to review nearby passes.

![Six aircraft cards on the round display](Overhead-Aircraft-Preview.png)

## Run the demo

Open [Overhead.ino](Overhead/Overhead.ino) in Arduino IDE with the rest of the sketch folder intact. The demo runs without Wi-Fi. Follow the [setup guide](START-HERE.md) for the 8 MB board settings, controls and live traffic configuration.

Keep your Wi-Fi password and home coordinates in a local copy of Config.h. Check your diff before pushing any configuration changes.

## Aircraft artwork

The firmware includes 104 local drawings covering [118 type codes](AIRCRAFT.md). Use the [profile generator](Artwork/profiles.js) to rebuild the artwork.

Live traffic comes from [adsb.fi](https://adsb.fi/) for personal, non-commercial use. Route estimates come from [ADSBDB](https://www.adsbdb.com/). For casual spotting only.
