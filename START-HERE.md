# Build your own Overhead V4

[Overview](README.md) · [How it works](HOW-IT-WORKS.md) · [Troubleshooting](#troubleshooting)

Get a working radar on the bare Dial first. The offline demo tests the hardware and upload. Live mode adds Wi-Fi and aircraft data. Print the stand after both work so the rear buttons and USB port stay easy to reach.

[Parts](#1-gather-the-parts) · [Apps](#2-download-the-project-and-apps) · [Board package](#3-install-the-m5stack-board-package) · [Libraries](#4-install-the-arduino-libraries) · [USB](#5-connect-the-dial) · [Demo](#6-upload-the-offline-demo) · [Live mode](#7-switch-to-live-traffic) · [Printing](#8-print-and-assemble)

## 1. Gather the parts

### Bill of materials

| Quantity | Item | What to use it for |
| --- | --- | --- |
| 1 | [M5Stack Dial v1.1, SKU K130-V11](https://docs.m5stack.com/en/core/Dial_v1.1) | The complete round unit with Stamp-S3A, 8 MB flash, touchscreen, push button and rotating ring. Keep the threaded rear mounting nut for assembly. |
| 1 | USB-C **data** cable | Connect the USB-C end to the Dial. Use USB-A or USB-C at the computer end. A charging-only cable can light the screen but cannot upload code. |
| 1 | Mac, Windows or Linux computer with internet | Install the tools and upload the firmware. The computer can be disconnected afterward. |
| 1 | 5 V USB power source | Use the computer during setup. For the desk, reuse a USB wall adapter or a power bank that stays on at low current. |
| 1 | Internet-connected 2.4 GHz Wi-Fi network | Needed for live traffic only. Have its name and password ready. Avoid networks requiring a browser sign-in. |

**For the enclosure** use a 3D printer or print service, PLA and the [stand files](Hardware/Stand-v2). The reference setup is a Bambu Lab P1S with a 0.4 mm nozzle. Allow about 75 g of PLA for one stand, the test pieces and one optional cap, plus extra for retries. A reference slice used about 53 g for the stand alone.

The basic build uses one cable. The display, controls and Wi-Fi are built in. Leave the green power terminal and both expansion ports empty. You can skip soldering, an antenna, a separate ESP32, a Raspberry Pi and an API subscription. The [external indicator light](HOW-IT-WORKS.md#optional-nearby-light) is optional.

## 2. Download the project and apps

1. On the [Overhead repository](https://github.com/BenjaminLiu6194/Overhead), choose **Code → Download ZIP**. If someone gave you the project ZIP, start with that file. A private repository requires access to download.
2. Extract the entire ZIP. Open the folder containing this guide, then locate [Overhead/Overhead.ino](Overhead/Overhead.ino). Keep the inner folder named `Overhead` and leave the nine `.h` files beside the `.ino`. Arduino calls this folder a *sketch*.
3. Install **[Arduino IDE 2](https://www.arduino.cc/en/software/)** for your operating system. These steps use the desktop application, tested with 2.3.11. Open it and let the first-time setup finish.
4. If printing on a Bambu printer, install [Bambu Studio](https://bambulab.com/en/download/studio) ([official releases](https://github.com/bambulab/BambuStudio/releases)). You can leave it closed until step 8.

You only need the Arduino app to program the Dial. It includes **Boards Manager** for the hardware and **Library Manager** for the code that drives it.

## 3. Install the M5Stack board package

1. On **macOS**, open **Arduino IDE → Settings**. On **Windows or Linux**, open **File → Preferences**.
2. Find **Additional boards manager URLs** near the bottom. Click the list button and add this URL on its own line. Keep any existing URLs.

   ```text
   https://static-cdn.m5stack.com/resource/arduino/package_m5stack_index.json
   ```

3. Click **OK** in both windows. Wait for the board index to refresh.
4. Open **Boards Manager** in the left sidebar. Search for `M5Stack`. Select **M5Stack** by **M5Stack official**, choose version **3.2.2** in the version menu and click **Install**. Wait until it says **Installed**.
5. Choose **Tools → Board → M5Stack → M5Dial**. If you use the board search box instead, search for `M5Dial` and pick the entry under M5Stack.

The board package is named **M5Stack**. The board and its driver library are both named **M5Dial**.

[M5Stack board installation guide](https://docs.m5stack.com/en/arduino/arduino_board) · [Arduino preferences screenshots](https://support.arduino.cc/hc/en-us/articles/360016466340-Add-third-party-platforms-to-the-Boards-Manager-in-Arduino-IDE)

## 4. Install the Arduino libraries

Open **Library Manager** in the left sidebar. Search for the names below. To reproduce the tested build, install them in this order using each result’s version menu. If prompted about missing dependencies, choose **Install All**. Confirm each installed version afterward.

| Search name | Tested version | Purpose |
| --- | --- | --- |
| `M5GFX` | 0.3.2 | Screen and drawing operations |
| `M5Unified` | 0.3.2 | Board hardware, input and power support |
| `M5Dial` | 1.0.3 | Dial-specific driver, including the encoder |

Wi-Fi, HTTPS, FreeRTOS and `cJSON` come with the board package. Leave `USE_BEACON` at `0`. The default build needs no LED library.

[Library Manager instructions](https://support.arduino.cc/hc/en-us/articles/5145457742236-Install-libraries-in-the-Arduino-IDE)

## 5. Connect the Dial

1. In the IDE, choose **File → Open** and select `Overhead/Overhead.ino`. You should see `Config.h`, `Screen.h` and other tabs. If a tab is hidden, use the tab list at the right edge of the editor.
2. Note the entries under **Tools → Port** before plugging in. Connect the cable directly from the computer to the rear USB-C socket. A factory app may start.
3. Choose the port that appeared under **Tools → Port**. Typical names are `/dev/cu.usbmodem…` on macOS, `COM…` on Windows or `/dev/ttyACM…` on Linux. If several appear, unplug the Dial and check which one disappears. If the IDE calls it an unknown device, select **M5Dial** manually.
4. Open **Tools** and check the following settings. These labels correspond to the M5Stack 3.2.2 package.

### Choose the board settings first

| Tools menu | Choose |
| --- | --- |
| Board | `M5Dial` |
| Flash Size | `8MB (64Mb)` |
| Partition Scheme | `8M with spiffs (3MB APP/1.5MB SPIFFS)` |
| USB Mode | `Hardware CDC and JTAG` |
| USB CDC On Boot | `Enabled` |
| Upload Mode | `UART0 / Hardware CDC` |
| Upload Speed | `921600` |
| PSRAM | `Disabled` |
| Erase All Flash Before Sketch Upload | `Disabled` |

**Use the 8 MB partition scheme for both modes.** The demo and live builds both exceed the small 1.25 MiB app slot. The selected layout gives the sketch 3,342,336 bytes. Uploading replaces the existing app. Changing partitions can make old filesystem data inaccessible, so back up anything you need first.

## 6. Upload the offline demo

1. Click the [Config.h](Overhead/Config.h) tab. Leave `constexpr bool DEMO = true;` in place. You can leave the network fields alone.
2. Click **Verify** (check mark). Wait for compilation to finish. This checks the code without writing to the Dial. The first build may take a few minutes.
3. Click **Upload** (right arrow). Wait for **Done uploading** before disconnecting the cable. If it stalls at `Connecting…`, follow [download mode](#enter-download-mode).
4. The Dial should start on a moving radar at **10 NM**. Tap the yellow plane near the center immediately after startup. Its card should say **DEMO**, **UAL857**, **SFO → PVG** and **Boeing 777-300ER**. The route is a built-in example. If the planes have moved, tap a plane and turn the ring to find UAL857.

### Test the controls

A **tap** touches the glass. A **click** presses the display down until the button underneath moves, then releases it.

| Try this | Expected result |
| --- | --- |
| Turn the ring on the radar | Zoom between 2, 5, 10, 15 and 25 nautical miles (NM). The label is the distance from the center to the outer ring. |
| Tap a plane or empty map space | Open that plane, or the nearest visible aircraft if you tapped empty space. The nearest aircraft is yellow. |
| Turn the ring on a flight card | Browse aircraft inside the current range. Tap to return to the map. |
| Click and release | View up to eight nearby passes within 1 NM. Turn to browse, then tap to return. An empty log says `NO PASSES`. |
| Hold the screen down for two seconds, then release | Enter standby. Tap or click once to wake. Turning the ring alone does not wake the screen. |

## 7. Switch to live traffic

Open **Config.h**. Edit the existing lines at the top. Do not paste a second set of declarations. This example uses a public location near San José airport and dummy credentials.

```cpp
constexpr bool DEMO = false;
constexpr char WIFI_NAME[] = "ExampleNetwork";
constexpr char WIFI_PASS[] = "ExamplePassword";
constexpr double CENTER_LAT = 37.36;
constexpr double CENTER_LON = -121.93;
constexpr char LOCAL_TZ[] = "PST8PDT,M3.2.0,M11.1.0";
constexpr bool COARSE_QUERY = true;
```

1. Replace the two example strings with your network name and password. Keep the double quotes and semicolons. Inside a string, type `\"` for a literal quote and `\\` for a literal backslash.
2. In [Google Maps](https://maps.google.com/), right-click your chosen map center and click the decimal coordinates to copy them. Put the first number in `CENTER_LAT` and the second in `CENTER_LON`, without quotes. Keep both signs. California longitudes are negative.
3. Use the example `LOCAL_TZ` for US Pacific time. For US Eastern time use `"EST5EDT,M3.2.0,M11.1.0"`. This controls the local time shown for a pass. Keep `COARSE_QUERY = true` to round the map center sent to the traffic service.
4. Confirm `DEMO = false` and `LOOK_UP_ROUTES = true`. Save, check the board and port, then click **Upload** again. Editing the file alone does not update the Dial.
5. You may briefly see **Checking for WiFi** and **Syncing clock**. Wait for the radar. Zoom out to **25 NM**, tap an aircraft and look for **adsb.fi** at the top of its card. Leave an airline flight selected for a few seconds. If the card shows live altitude and speed but says `route unknown`, the live feed is working.

**Keep your configured copy private.** Wi-Fi credentials and the exact center are compiled into live firmware. Never commit your edited `Config.h`, post your binary or send someone that working folder. Share a clean repository ZIP. To move the radar, edit the center and network as needed and upload again. There is no automatic GPS or phone setup.

## 8. Print and assemble

### Print the stand

The three version labels refer to separate parts. **V4** is the firmware, **v2** is the stand, and **R3** is the optional rear cap. All supplied STL files use millimeters and are already oriented for the print bed. Keep **100% scale**.

| Print in this order | File and purpose |
| --- | --- |
| Check the opening | [Stand-Fit-Ring.stl](Hardware/Stand-v2/Stand-Fit-Ring.stl) tests the 45.10 mm hole and 2.80 mm clamping thickness. Remove it after testing. |
| Optional lettering check | [Look-Up-Test.stl](Hardware/Stand-v2/Look-Up-Test.stl) tests the engraving on your chosen plate and filament. |
| Choose one stand | [Plain](Hardware/Stand-v2/Overhead-Plain-v2.stl) or [LOOK UP](Hardware/Stand-v2/Overhead-Look-Up-v2.stl). Both fit the same Dial. |

1. In **Bambu Studio**, choose your printer, installed nozzle, actual build plate and PLA profile. Import the test ring from `Hardware/Stand-v2`. For a P1S with a 0.4 mm nozzle, start with **0.20 mm** layers including the first, **4 walls**, **5 top and 5 bottom layers**, **20% gyroid** and **supports off**.
2. Click **Slice plate**. Check the first layer in **Preview**, then print. Let it cool. With USB unplugged, unscrew the large rear retaining nut by hand. Slide the test piece over the threaded body, then try the nut from behind. It should start easily and clamp the sample. Remove the nut and sample. If the hole binds, check for a flared first layer before printing the full stand.
3. Import one stand. Keep the broad front face flat against the bed, with the foot rising diagonally. For the engraved version, print the small lettering sample first. The letters look reversed from above on layer one. Leave them that way.
4. Slice and inspect the first four layers and the sloping foot. Each new layer of the foot should overlap the previous one. Print and let the part cool. [See the orientation diagram and fit dimensions](HOW-IT-WORKS.md#why-the-stand-prints-face-down).

### Mount the Dial

1. Disconnect USB. Leave the small screws and the Stamp-S3A module in place. Remove only the large threaded mounting nut if it is still on.
2. Stand the print on its foot. Insert the Dial from the **front** with the orange face toward you, the top marker up and USB-C pointing down.
3. Hold the body steady. Start the original nut from the rear and tighten it by hand until the body stays put. Stop if it binds. Turn the front ring through a full rotation and check that the screen still clicks.
4. For an optional thread cover, follow the [R3 cap instructions](Hardware/Rear-Cap-R3/README.md). The **R3 test ring** checks grip on the exposed threads. It is a different part from the stand fit ring. Leave the original nut installed, align the notch with USB-C and avoid forcing the cap.
5. Plug USB-C back in, route the cable loosely behind the stand and power it from a 5 V USB adapter. Confirm the connector seats fully, the stand rests flat and the live map returns after a restart.

The screen enters standby after an hour of inactivity. Unplug USB for a full power-off on this USB-only build.

## Troubleshooting

### Enter download mode

If uploads stall, close Serial Monitor and disconnect USB. On the back, find the **Stamp-S3A** module inside the orange frame. Look for the small **BTN / 0** marking near the middle of its printed label. This is **G0** (zero). Hold that button while plugging the USB data cable into the computer, then release it. Reselect the port if it changed and click **Upload**. After the upload, reconnect normally with G0 released if the screen stays blank. [M5Stack’s illustrated upload guide](https://docs.m5stack.com/en/arduino/m5dial/program)

| Symptom | What to check |
| --- | --- |
| No port, even though the screen lights up | Try a known data cable and another USB port directly on the computer. Check [download mode](#enter-download-mode). |
| `M5Dial` absent from the board menu | Check the full index URL and install the M5Stack board package in step 3. |
| `M5Dial.h: No such file or directory` | Install the M5Dial library and dependencies in step 4. Check that you opened the whole sketch folder. |
| Sketch too large | Recheck **both** Flash Size and Partition Scheme in step 5. Changing boards can reset those settings. |
| Still seeing `DEMO` or `EDIT CONFIG` | Check which sketch you opened, set `DEMO` to `false`, replace the placeholder network name, save and upload again. |
| Stuck on `Checking for WiFi` | Check the network name, case, password and 2.4 GHz availability. Try a compatible hotspot without a sign-in page. |
| Stuck on `Syncing clock` or `NETWORK / TLS` | Try a network that allows internet time and HTTPS. Keep certificate checks enabled. |
| `HTTP 429` | Leave it powered and wait five minutes for the automatic retry. |
| `NO TARGETS` | The feed responded. Zoom out to 25 NM and compare with the [adsb.fi map](https://globe.adsb.fi/). |
| `STALE` or `CHECK DATA` | Old or incomplete traffic was discarded. Check internet access and wait for a fresh response. |
| `searching`, `route unknown` or the wrong airport | Keep one airline card open. Check the [route diagnostics](HOW-IT-WORKS.md#check-a-questionable-route) before changing Wi-Fi or reflashing. |
| Screen goes dark or the power bank switches off | Tap or click to wake. If it lost power, use a wall adapter or a bank with an always-on mode. |

[Back to the project](README.md) · [Explore the internals and edit the code](HOW-IT-WORKS.md)
