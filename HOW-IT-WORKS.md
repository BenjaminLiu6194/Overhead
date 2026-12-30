# How Overhead works

[Overview](README.md) · [Build and upload](START-HERE.md) · [Controls](START-HERE.md#test-the-controls)

The Dial answers three different questions about a plane. Its **position** comes from a live traffic report. Its **model** comes from a type code and a local catalog. Its **destination** is a separate estimate that the Dial checks against the aircraft’s movement. A wrong airport can appear alongside an accurate position and model.

[Connections](#dial-and-connections) · [Traffic API](#live-traffic) · [Route API](#how-the-destination-is-chosen) · [Artwork](#aircraft-artwork) · [Stand and cap](#why-the-stand-prints-face-down) · [Source files](#where-to-edit)

## Dial and connections

The [M5Stack Dial v1.1](https://docs.m5stack.com/en/core/Dial_v1.1) contains an ESP32-S3, 8 MB of flash, a 240 × 240 round display, a touch sensor, a rotary encoder and a button under the display. All are connected internally. The USB-only version uses the same socket for programming and desk power.

| Connection or control | Function in Overhead |
| --- | --- |
| Rear USB-C | A computer supplies power and transfers firmware. A 5 V USB adapter or power bank supplies power after setup. |
| 2.4 GHz Wi-Fi | The Dial connects directly to internet time servers and HTTPS data services. It needs no laptop, local server, phone pairing or dedicated ADS-B receiver. |
| Rotating ring | The encoder on GPIO40/41 reports direction and movement. Four pulses make one step by default. The current screen determines whether a step zooms or browses cards. |
| Touchscreen | The FT3267 reports touches. The app selects the closest icon within 19 pixels of the tap, otherwise the nearest visible plane to home. |
| Front press | The physical button on GPIO42 opens the pass log on a short click and requests standby on a long hold. The rear G0 button is for programming. |
| Red PORT.A, black PORT.B and green power terminal | Leave all three unused for the basic build. Only the optional light below needs PORT.B. |

### Optional nearby light

Overhead includes an off-by-default output for a [three-LED M5Stack Unit RGB, U003](https://docs.m5stack.com/en/unit/Unit_RGB). This is separate from the screen.

1. Disconnect USB before accessing PORT.B. The standard cap has a USB-C notch only. This expansion needs clearance for a second cable, so check the connector position and adapt the cap before printing if needed.
2. Use the keyed four-wire HY2.0-4P cable to connect the RGB unit to **black PORT.B**. The cable carries ground on black, 5 V on red and LED data on yellow (GPIO2). The unit leaves white unused.
3. In Arduino IDE’s Library Manager, install **Adafruit NeoPixel**. Change `#define USE_BEACON 0` to `#define USE_BEACON 1` in [Config.h](Overhead/Config.h) and upload again.
4. With the default `NEAR_NM` of 1.0, the unit glows amber when the nearest plane is within 1 NM. It clears when traffic leaves the radius, data goes stale or the display enters standby. The demo starts with an aircraft inside the radius.

## Live traffic

[Overhead.ino](Overhead/Overhead.ino) reads the controls and redraws the screen about every 60 ms. A separate FreeRTOS task in [Live.h](Overhead/Live.h) handles Wi-Fi, clock synchronization and HTTPS. It hands the latest complete traffic update to the display through a single-slot queue. The Dial can keep responding to the knob while a request is in progress.

```mermaid
flowchart TD
    A["adsb.fi nearby aircraft"] --> B["Filter positions and sort by distance"]
    B --> C["Radar and nearby pass log"]
    C --> D["Open a flight card"]
    D --> E["Type code selects local artwork"]
    D --> F["Eligible callsign triggers route lookup"]
    F --> G["Check each leg against the plane"]
    E --> H["Flight card"]
    G --> H
```

### What the Dial requests

The [adsb.fi open data API](https://github.com/adsbfi/opendata) provides positions. The current firmware uses public endpoints and requires no API key. The demo generates its own aircraft and makes no requests.

```http
GET https://opendata.adsb.fi/api/v3/lat/{latitude}/lon/{longitude}/dist/{radius_nm}
```

With the example center `37.36, -121.93` and `COARSE_QUERY = true`, the request uses [37.4000, -121.9000 and a 30 NM radius](https://opendata.adsb.fi/api/v3/lat/37.4000/lon/-121.9000/dist/30). The extra 5 NM covers the offset introduced by rounding. The exact saved center still drives the display. Turning coarse queries off sends four decimal places and requests 25 NM.

1. **Connect.** The network task joins Wi-Fi and synchronizes the clock for HTTPS and local pass times. Certificate checks use the board’s certificate bundle or [Roots.h](Overhead/Roots.h).
2. **Read.** [Feed.h](Overhead/Feed.h) reads one aircraft object at a time from the JSON response. It skips ground reports, invalid or missing coordinates and positions older than 45 seconds.
3. **Plot.** [Traffic.h](Overhead/Traffic.h) converts each position to an east and north offset in nautical miles and keeps the closest 48 within 25 NM. Changing zoom uses this list immediately.
4. **Refresh.** After a successful fetch the worker waits about 10 seconds before requesting traffic again. The sweep is an animation. At 360 knots a plane can move 1 NM in 10 seconds. Failed updates clear the map, and data older than 45 seconds is discarded. HTTP 401, 403 or 429 pauses traffic requests for five minutes. Other traffic errors normally retry after one minute.

### Read the display

North is up. The white center is the saved location. The three rings mark one third, two thirds and all of the selected radius. An aircraft 5 NM east of home is halfway to the right edge at 10 NM. At 5 NM it moves to the rim. Its icon can still point west if it is flying toward you.

| Card or icon | Source and meaning |
| --- | --- |
| Flight ID | The `flight` callsign, then the `r` registration, then the `hex` transponder address if available. |
| Model | The `t` ICAO aircraft type code. For example, `B77W` selects the Boeing 777-300ER. |
| Altitude and ground speed | `alt_baro` in feet and `gs` in knots. A dash means the measurement is missing. |
| Vertical rate | `baro_rate`, falling back to `geom_rate`, in feet per minute. The sign determines climb or descent. |
| Track | `track` is the aircraft’s direction of travel over the ground, clockwise from true north. Wind can make the nose point elsewhere. A dot means the track is unavailable or the plane is too close to the rim for the full icon. |
| Distance | Horizontal distance from the saved center. Altitude does not enter this calculation. |
| Airline | An accepted ADSBDB airline name when present, otherwise a known callsign prefix such as `UAL` for United. |
| Airports | The selected flight leg, checked separately as described below. |

## How the destination is chosen

The traffic feed can tell the Dial that a plane is transmitting `UAL857`. A callsign alone can correspond to a reused flight number, an old schedule or a trip with several stops. Overhead checks the candidate airports before displaying them.

### Two route sources

Pause on an airline card for **450 ms**. The Dial skips lookups while you spin past flights. Only a reported airline-style callsign qualifies. A registration or transponder address used as a fallback label never triggers a lookup.

| Order | Request for UAL857 | What the response supplies |
| --- | --- | --- |
| 1 | [Virtual Radar Server standing data via adsb.lol](https://vrs-standing-data.adsb.lol/routes/UA/UAL857.json) | An ordered `_airports` list for the matching callsign. |
| 2 | [ADSBDB](https://api.adsbdb.com/v0/callsign/UAL857) | An origin, optional midpoint, destination and sometimes an airline name. Used if the first source yields no acceptable leg and the card is still selected. |

```http
GET https://vrs-standing-data.adsb.lol/routes/{first_two_characters}/{callsign}.json
GET https://api.adsbdb.com/v0/callsign/{callsign}
```

For `UAL857`, the directory is `UA`, the first two characters of the callsign. Only the callsign goes in these route requests. The Dial keeps the plane’s coordinates, track, altitude and vertical rate local for the checks. Turn off both lookups with `LOOK_UP_ROUTES = false`. The traffic feed and model artwork still work.

### How the checks work

[Routes.h](Overhead/Routes.h) checks the returned callsign and requires usable airport coordinates. It prefers three-character IATA codes, with four-character ICAO codes as a fallback. For a sequence of three airports, it considers the first-to-second and second-to-third legs separately.

1. **Distance.** Add the distances from origin to plane and plane to destination, then subtract the direct airport-to-airport distance. The extra distance must fit within 10% of the leg length, with a minimum allowance of 60 NM and a maximum of 400 NM.
2. **Climb and descent.** Below 18,000 ft, a substantial climb should be within 100 NM of the origin and a substantial descent within 100 NM of the destination. On legs longer than 200 NM, a climb close to the destination or a descent close to the origin can also disqualify the leg. The vertical-rate threshold is 250 ft/min below 5,000 ft and 500 ft/min otherwise.
3. **Direction.** At or above 18,000 ft, with a valid track and more than 60 NM to go, the Dial rejects a course more than 100° away from the destination bearing. This avoids judging a low aircraft on its approach turns. If altitude is missing, only the distance and airport checks apply.
4. **Ambiguity.** When several legs fit, a high-altitude track can break the tie if one leg is at least 45° better aligned than the next. Otherwise the source yields no confident match. The Dial tries the fallback when available.

**Example.** For a plane near San Francisco, an old entry for Seoul to Shanghai can have the right callsign. Flying via the Bay Area adds thousands of nautical miles to that route, so the distance check discards it. A San Francisco to Shanghai leg may fit. Two different flights departing San Francisco can still look similar soon after takeoff.

### Check a questionable route

- **`searching`** means the lookup is pending. Requests share the traffic worker and may wait for the next refresh. Changing the selection invalidates the previous request.
- **`route unknown`** means no usable answer was available, including after a timeout. A non-eligible ID can appear alone. Neither condition prevents the aircraft model or position from displaying.
- **A plausible but wrong airport** can still result from a stale schedule, a diversion or two routes with similar tracks. Compare the callsign, date and time against the airline’s flight status. Pass history uses a saved position and a callsign lookup, not a dated booking record.
- **To see which service answered**, connect USB, select the Dial’s port and open **Tools → Serial Monitor** at **115200 baud**. Open an uncached airline flight and pause. Look for a line like `Route UAL857: SFO -> PVG (VRS)` or `Route UAL857: no match (ADSBDB, HTTP 404)`. Close Serial Monitor before uploading again.

The RAM cache holds 12 replies keyed by callsign. A successful route lasts up to 60 minutes by default and is rechecked against the observed aircraft. A failed reply is cached for one minute. The worker spaces lookup jobs by at least 1.5 seconds and pauses each provider independently for five minutes after HTTP 403 or 429. If a card times out, return to the map and reopen it to request another lookup.

## Aircraft artwork

![Six simulated flight cards with different aircraft profiles](Overhead-Aircraft-Preview.png)

The repository contains **104 aircraft drawings covering [118 type codes](AIRCRAFT.md)**. Similar variants can share a silhouette. The firmware selects the drawing and display name from the same type code. [Screen.h](Overhead/Screen.h) paints horizontal strips stored in [Profiles.h](Overhead/Profiles.h). It does not download an image when you open a card.

Each drawing is scaled to fit. Use the radar icon for direction and the type label to distinguish similar models. The card says **No aircraft model found** for unsupported types. A reported code is shown separately unless it is empty, `P` or `?`.

## Pass history and power

The Dial groups reports from the same transponder within 1 NM until more than five minutes pass between nearby observations. It retains the closest recorded position and local time for each of the last eight passes. The precise closest approach can occur between reports.

A two-second physical hold or one hour of inactivity starts standby. The display goes dark, Wi-Fi stops in live mode and no new passes are logged. The zoom and pass history stay in RAM. A tap or click wakes the display and consumes that first gesture. Removing USB power on the basic build clears the history.

[Standby.h](Overhead/Standby.h) uses the touch interrupt on GPIO14 and the front button on GPIO42. With an active USB host the default settings keep the serial connection available. On wall power the ESP32-S3 can enter light sleep. Touch wake still requires some power.

## Why the stand prints face down

![Side view of the stand with its front on the build plate and an enlarged view of the overlapping layers](Hardware/Stand-v2/Overhead-Print-Angle.png)

The [plain stand](Hardware/Stand-v2/Overhead-Plain-v2.stl) and [LOOK UP stand](Hardware/Stand-v2/Overhead-Look-Up-v2.stl) share a 45.10 mm opening and a 2.80 mm clamping surface. The Dial goes in from the front and its original nut secures it from behind. The finished stand leans back 30° and is about 58 mm wide, 104 mm deep and 99 mm tall.

In print orientation the foot rises **60° above the bed**. At a 0.20 mm layer height, each layer shifts sideways by about 0.115 mm. A 0.45 mm line still overlaps about 74% of the line below it. This is why the suggested setup starts with supports off. Check the actual toolpaths in your slicer. The 0.60 mm recessed letters close over on layer four at that layer height.

### How the stand and cap fit together

The stock orange retaining ring clamps the Dial to either stand. The [extra-firm R3 rear cap](Hardware/Rear-Cap-R3/Grip-R3-Cap.stl) then presses over the exposed threads. Its four spring arms each carry two teeth. These flex over the thread peaks and grip them from opposite sides. The toothed design held securely on the original build.

The stand’s 45.10 mm opening lets the threaded body pass through. The cap measures 40.40 mm across the unloaded teeth so they spring outward during installation. Keep both parts at 100% scale. Align the 16 mm notch with USB-C and follow the [cap fitting instructions](Hardware/Rear-Cap-R3/README.md).

For a custom opening, the [stand generator](Hardware/Stand-v2/CAD/OverheadV2.py) accepts a bore diameter in millimeters. From the repository root, run `python3 Hardware/Stand-v2/CAD/OverheadV2.py --out build --bore 45.10` with Python 3. It generates both stand designs. Use the STL files for printing and the upright STEP solids for CAD. Scaling the whole stand would also change the clamping thickness.

[Print settings and assembly order](START-HERE.md#print-the-stand-and-cap) · [M5Stack dimension drawing](https://docs.m5stack.com/en/core/Dial_v1.1#model-size)

## Where to edit

| Goal | Files and controls |
| --- | --- |
| Change network, location, brightness or initial zoom | [Config.h](Overhead/Config.h) has `WIFI_NAME`, `WIFI_PASS`, `CENTER_LAT`, `CENTER_LON`, `SCREEN_LEVEL` and `START_RANGE_NM`. |
| Reverse the knob or change display options | Try `DIAL_SIGN = -1`. Adjust `SHOW_NORTH`, `SHOW_NEAREST`, `SHOW_COUNT` and `SHOW_SWEEP` independently. |
| Change pass radius, idle or wake behavior | Use `NEAR_NM`, `IDLE_SECONDS`, `HOLD_MS`, `TAP_TO_WAKE` and `TURN_EXTENDS_TIME`. An idle timeout of zero disables automatic standby. |
| Change touch, click and ring behavior | [Overhead.ino](Overhead/Overhead.ino) handles input and screen changes. [Screen.h](Overhead/Screen.h) controls layout and airline labels. |
| Inspect network or route logic | [Live.h](Overhead/Live.h) sends requests, [Feed.h](Overhead/Feed.h) decodes reports and [Routes.h](Overhead/Routes.h) chooses a leg. [Traffic.h](Overhead/Traffic.h) handles the map, history and demo. |
| Change aircraft silhouettes | Edit [Artwork/profiles.js](Artwork/profiles.js). With Node.js installed, run `node Artwork/profiles.js` from the repository root to regenerate `Overhead/Profiles.h`. This step is only for artwork changes. |

After changing the sketch, [verify and upload again](START-HERE.md#6-upload-the-offline-demo). Keep personal settings out of commits.

**Data credits.** Live traffic comes from [adsb.fi](https://adsb.fi/) for [personal, non-commercial use](https://github.com/adsbfi/opendata). Route estimates use [Virtual Radar Server standing data](https://github.com/vradarserver/standing-data) via [adsb.lol](https://www.adsb.lol/) and [ADSBDB](https://github.com/mrjackwills/adsbdb). This display is for casual spotting only.
