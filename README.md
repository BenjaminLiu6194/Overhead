# Overhead

A desktop flight radar for the M5Stack Dial v1.1. Identify the plane you can hear outside or look back at what flew overhead.

Christmas gift for the goat Ethan Chu, also known as Avgeek Ethan.

**[Start here to edit the code and upload to the Dial](START-HERE.md)**

[Print the R3 rear cap and test ring](Hardware/Rear-Cap-R3)

## Try it in demo mode

V4 starts with simulated traffic and works offline. Tap the yellow plane near the center to open **UAL857**. You’ll see a Boeing 777-300ER on a sample flight from San Francisco (SFO) to Shanghai Pudong (PVG). Turn the ring to browse other planes, then tap to return to the radar.

## Navigate the Dial

A **tap** is a light touch on the glass. To **click**, press the screen down until you feel it move, then release.

| Action | Control |
| --- | --- |
| Zoom in or out | Turn the ring on the radar. The ranges are 2, 5, 10, 15 and 25 nautical miles (NM). |
| Identify a plane | Tap its icon. Tap empty space to open the nearest visible plane, highlighted in yellow. |
| Browse aircraft | Turn the ring with a flight card open to cycle through the planes in view. |
| Review nearby passes | Click the screen, then turn the ring to browse up to eight passes within 1 NM of home. Each card shows the local time of the closest recorded position. |
| Return to the radar | Tap any flight or pass card. |
| Sleep or wake | Press and hold for two seconds, then release. Tap or click to wake. Standby also starts after an hour of inactivity. |

### Read the radar

**Where is the plane?** North is up. The white center mark is home. The range at the top measures from home to the outer ring. At 10 NM, a plane 5 NM east of home appears halfway to the right edge. Zoom to 5 NM and it moves to the rim.

**Which way is it flying?** A plane east of you can be flying west. Its icon points left and its card reads `270 W`. The Dial shows **ground track**, measured clockwise from true north. A crosswind can make the plane’s heading (where its nose points) differ from its track. A dot means the track is missing or the plane is too close to the rim to draw its wings.

## Switch to live traffic

1. Open [Overhead.ino](Overhead/Overhead.ino) in Arduino IDE. Keep the sketch folder intact.
2. In [Config.h](Overhead/Config.h), enter your 2.4 GHz Wi-Fi details, set `CENTER_LAT` and `CENTER_LON`, and change `DEMO` to `false`.
3. Upload with the [8 MB board settings](START-HERE.md#choose-the-board-settings-first). Tap a plane and look for **adsb.fi** at the top of its card.

The radar stays centered on your saved coordinates. To move the center, change them and upload again. Keep your password and home coordinates out of Git.

## How the backend and APIs work

The Dial runs the app itself. [Live.h](Overhead/Live.h) fetches JSON over HTTPS in the background while the main loop handles the controls and display. You don’t need to host a server.

### Nearby traffic from [adsb.fi](https://adsb.fi/)

```http
GET https://opendata.adsb.fi/api/v3/lat/{latitude}/lon/{longitude}/dist/{radius_nm}
```

The Dial gets aircraft reports over Wi-Fi from adsb.fi. The rotating sweep is an animation.

1. **Fetch** nearby traffic. By default, the Dial rounds the center to 0.1° and requests a 30 NM radius. It waits 10 seconds after each successful fetch.
2. **Filter** the reports in [Feed.h](Overhead/Feed.h). V4 skips aircraft on the ground, invalid positions and positions older than 45 seconds.
3. **Plot** the planes. [Traffic.h](Overhead/Traffic.h) calculates how far east or west and north or south each plane is from home. It keeps the nearest 48 within 25 NM, so you can zoom without another request.

| Flight card | How V4 gets the value |
| --- | --- |
| Flight ID | Callsign (`flight`), falling back to registration (`r`) or transponder address (`hex`). |
| Model | The ICAO type code (`t`) selects a local model name. For example, `B77W` means Boeing 777-300ER. |
| Altitude and speed | `alt_baro` gives barometric altitude in feet. `gs` gives ground speed in knots. |
| Climb or descent | `baro_rate` or, if missing, `geom_rate`, in feet per minute. |
| Track and distance | `track` rotates the icon. The Dial calculates horizontal distance from home in NM. |

### Airline and route from [ADSBDB](https://www.adsbdb.com/)

```http
GET https://api.adsbdb.com/v0/callsign/{callsign}
```

When you pause on a card for about half a second, [Routes.h](Overhead/Routes.h) uses the airline callsign to look up the likely origin and destination. It caches matches for up to an hour. A route can be missing or outdated, especially for past passes. The Dial can still identify some airlines by prefix, such as `UAL` for United.

## Aircraft artwork

![Six sample flight cards showing different aircraft profiles on the round Dial display](Overhead-Aircraft-Preview.png)

V4 stores **104 side views for [118 aircraft type codes](AIRCRAFT.md)**. Similar variants share drawings. The same type code that selects the model name picks the illustration. [Screen.h](Overhead/Screen.h) draws it one horizontal strip at a time from [Profiles.h](Overhead/Profiles.h), so no image download is needed.

Each drawing is scaled to fit the card. Use the radar icon for direction. Unknown models get a radar symbol and the reported code, or `TYPE UNKNOWN` if the code is missing.

To change the artwork, edit [Artwork/profiles.js](Artwork/profiles.js), run `node Artwork/profiles.js` from the repository root, then upload the sketch again.

---

For casual spotting only. Traffic data courtesy of [adsb.fi](https://github.com/adsbfi/opendata) for personal, non-commercial use. Route estimates courtesy of [ADSBDB](https://www.adsbdb.com/).
