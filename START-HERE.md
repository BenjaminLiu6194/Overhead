# Overhead v4 for M5Dial v1.1

Open **Overhead/Overhead.ino** from this folder in Arduino IDE. Keep the ten sketch files together. Use the **Config.h** tab for settings. This copy starts in demo mode with simulated traffic and no Wi-Fi connection.

## Upgrade and try the aircraft profiles

1. Unzip this package into a new folder. Keep your existing v3 sketch as a backup. No new Arduino libraries are required.
2. For a preview, keep DEMO set to true, upload, tap a plane and turn the dial. The initial 10 NM view includes a 777, A380, 747, Cessna 172, Dash 8 and CRJ. Zoom out to 15 NM to find the 787. Simulated traffic moves over time.
3. For live use, copy your own v3 Config.h into the new Overhead folder before opening the sketch, or enter your settings as described below. Confirm DEMO is false, then upload. This download contains no private Wi-Fi or home settings.

Each flight and pass shows an original side profile selected from the type code supplied by the feed. The 104 illustrations cover 118 codes. Similar variants sometimes share a profile. The drawings are scaled individually for readability, with details simplified at screen resolution. A side view may hide engines on the opposite side. The graphic identifies a type and does not indicate the direction of travel. Use TRACK (DEG) for that.

An unsupported code shows a radar marker and the code. Missing types show TYPE UNKNOWN. The lookup runs locally with no image downloads. The compact airport pair appears when a route is available. See AIRCRAFT.md for the code list.

## Flight and pass cards

Tap the yellow UAL857 aircraft in the demo to see the sample SFO to PVG route. All demo details are simulated. Other sample flights show just the identifier when the route is unavailable. Turn the dial to browse, tap to return, or click the display to view nearby passes. The included preview uses example values.

- Airport codes show the likely origin and destination from [ADSBDB](https://www.adsbdb.com/). They can be missing or outdated and do not confirm diversions. Multi-leg matches with an intermediate stop are omitted. A route on a past pass is a callsign match, not a historical flight record.
- In live mode the Dial sends the selected airline-style callsign to ADSBDB over HTTPS after a short pause. It does not send Wi-Fi credentials or home coordinates to ADSBDB. Set LOOK_UP_ROUTES to false to turn off that lookup. ROUTE_DELAY_MS and ROUTE_CACHE_MINUTES control selection delay and temporary memory caching. A request may wait for the next traffic refresh.
- The card shows an airline from the route or a common callsign prefix, and expands common type codes. Other types keep their ICAO code. When there is no callsign the ID can be a registration or transponder address.
- Altitude is barometric. Speed is over the ground in knots. Track is motion clockwise from true north, in degrees and compass points. Distance is horizontal from home. Vertical rate uses barometric data first, then geometric data. Missing measurements show dashes.
- CLOSEST PASS / LOCAL shows the local date and time of the closest recorded pass using LOCAL_TZ. Current flight cards omit the position time to make space for the aircraft.

## Choose the board settings first

The original 1.25 MiB application slot fits the demo. The live build needs a larger slot for Wi-Fi and HTTPS. For the 8 MB ESP32-S3 reported by your Dial, choose these entries in the Tools menu after selecting the board.

| Tools menu | Selection |
| --- | --- |
| Board | M5Dial |
| Flash Size | 8MB (64Mb) |
| Partition Scheme | 8M with spiffs (3MB APP/1.5MB SPIFFS) |
| USB CDC On Boot | Enabled |
| Port | The Dial's /dev/cu.usbmodem… port |

Changing the partition layout can make files stored in the old SPIFFS area inaccessible. Overhead uses no SPIFFS files. Leave full flash erase disabled. The verified app limit with this layout is 3,342,336 bytes.

Upload with the arrow in Arduino IDE. If the port is missing, hold the rear G0 button while connecting the data cable, then release G0 and select the new port. After the upload finishes, unplug and reconnect normally with G0 released if the screen stays dark.

## Test the controls

- The white center mark is home. North is up. The distance label gives the radius of the outer ring. 10 NM means 18.52 km or about 11.5 miles from the center. Each inner ring marks one third of the current radius.
- Turn the ring to zoom between 2, 5, 10, 15 and 25 NM. The nearest flight is yellow. A dot represents a plane at the rim or a report without a usable track. Footer labels may shift or hide when they would cover aircraft.
- Tap a plane for details. An empty tap opens the closest visible flight. Turn to browse, then tap to return. The top of the flight card shows DEMO or adsb.fi.
- Click the screen to see up to eight nearby passes. Hold it until it physically clicks and keep holding for two seconds to enter standby. Lift your finger before tapping to wake.
- To test the timeout, temporarily set IDLE_SECONDS to 15 and upload. Wait ten seconds, turn the dial one notch, then wait another ten seconds. The screen should still be on. Five seconds later it should darken. Tap once to return to the radar without opening a card. Restore IDLE_SECONDS to 60 * 60 and upload again.

## Center live flight data on your house

1. In [Google Maps](https://maps.google.com), right-click the spot to use as the center. Click the pair of decimal numbers at the top to copy them. Keep these numbers and the Wi-Fi password private.
2. In Config.h, put the first number in CENTER_LAT and the second in CENTER_LON. Use plain numbers without quotes. Keep the minus sign for longitude in California. The shipped example, 37.36 and -121.93, is near San Jose airport.
3. Enter your 2.4 GHz network name and password inside the quotes for WIFI_NAME and WIFI_PASS. Escape any double quote or backslash with a backslash. LOCAL_TZ already uses Pacific time with daylight saving.
4. Set DEMO to false, save, and upload again. The Dial should connect, sync its clock, then fetch aircraft. Wait for the first successful response and start at 10 or 25 NM. Tap a flight and check for adsb.fi on its card.
5. Keep COARSE_QUERY true for privacy. Only a location rounded to the nearest 0.1 degree goes to adsb.fi over HTTPS. The feed request covers 30 NM so rounding leaves room for the full 25 NM map. The Dial computes positions and distances from the precise coordinates in Config.h. If you turn this option off, the query includes four decimal places.

Before gifting the Dial, replace your Wi-Fi and coordinates with your friend's settings or reflash the original demo configuration. Use a clean copy of this ZIP when sharing source. Wi-Fi and location settings are compiled into live firmware.

## Check accuracy

Compare a callsign on the [adsb.fi map](https://globe.adsb.fi/) with the same flight on the Dial. Use north-up orientation and compare similar timestamps. An aircraft 5 NM east should be halfway from the center to the right edge at 10 NM. It should move to the rim when you zoom to 5 NM. Compare the horizontal distance, not the aircraft's altitude.

The animation only draws a sweep. The feed waits 10 seconds between successful requests, plus network time. At 360 knots, an aircraft covers 1 NM in 10 seconds. A difference of that size can come from the timing alone. The website and Dial use the same network, so this checks the Dial's display and calculations, not the underlying accuracy of the receiver reports.

The Dial keeps the closest 48 aircraft, excluding ground reports, missing coordinates and positions reported as more than 45 seconds old. Data coverage varies. This is a personal plane-spotting display. Do not rely on it for navigation or safety decisions.

## Power and customization

The default timeout counts one hour from the last touch, click or completed ring step. The radar stays dark until a tap or physical click. Turning the ring while dark does nothing. The first wake gesture is consumed. The selected zoom and pass history survive standby. No new passes are logged while asleep.

Standby blanks the backlight, sleeps the LCD, stops animation and turns off the optional beacon. Live mode lets an in-progress request finish, discards it and turns off Wi-Fi. Once the radio stops, the ESP32-S3 can enter light sleep with wake inputs on GPIO14 and GPIO42. A timer checks the inputs periodically without illuminating the display. While connected to a USB host such as your Mac, the processor polls for touches to keep the serial port available. A wall charger or power bank lets it use light sleep. The touchscreen must remain powered for tap wake, so current draw is never zero. Test the display on a wall charger if a power bank shuts off under light load.

| Config.h setting | Adjustment |
| --- | --- |
| IDLE_SECONDS | 3600 for one hour, 7200 for two hours, 0 for no idle timeout |
| HOLD_MS | 2000 for a two-second physical hold, 0 disables manual standby |
| TAP_TO_WAKE | false requires a physical press to wake |
| TURN_EXTENDS_TIME | false makes rotation independent of the timer |
| LIGHT_SLEEP | false keeps touch polling active even away from a computer |
| KEEP_USB_ONLINE | true avoids losing USB serial during sleep when a host is detected |
| RADAR_RADIUS_PX | 100 to 117, default 116 |
| START_RANGE_NM | 2, 5, 10, 15 or 25 |
| SHOW_NORTH, SHOW_NEAREST, SHOW_COUNT, SHOW_SWEEP | Set any to false to hide that element |
| SCREEN_LEVEL | 1 to 255 |
| NEAR_NM | Radius for pass history and the optional LED |

## Troubleshooting and verification

- **EDIT CONFIG** means the network name is still a placeholder. **CHECK WI-FI** appears while connecting. If it persists, check credentials and 2.4 GHz support.
- **SYNC CLOCK** requires internet time synchronization. **NETWORK / TLS** means a connection or certificate check failed. Keep certificate validation enabled. **HTTP 429** pauses requests for five minutes.
- **NO TARGETS** means the feed returned no visible airborne aircraft within range. Try 25 NM. **STALE** clears old live positions until an update arrives.
- If tap wake is unreliable, press the front button to wake and test with LIGHT_SLEEP set to false. If the USB port disappears, unplug and reconnect normally.
- Both demo and live builds were compiled for M5Stack 3.2.2, M5Dial 1.0.3, M5Unified 0.3.2 and M5GFX 0.3.2. Control logic, the timer, simulated GPIO wake, Wi-Fi transitions, coordinates and sample feed parsing passed desktop simulations. Actual power consumption, touch wake and live data still need an on-device check. The preview is rendered from the sketch's drawing calls.

Route data from [ADSBDB](https://www.adsbdb.com/). See [provider documentation and conditions](https://github.com/mrjackwills/adsbdb). The live route endpoint was not verified on the device.

Traffic data courtesy of [adsb.fi](https://adsb.fi/). Personal, non-commercial use only. [API and terms](https://github.com/adsbfi/opendata) · [M5Dial hardware](https://docs.m5stack.com/en/core/Dial_v1.1) · [Upload instructions](https://docs.m5stack.com/en/arduino/m5dial/program)
