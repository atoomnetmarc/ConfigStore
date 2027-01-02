# ConfigStore browser demo

This demo runs the firmware of the [example project](../example-project/src/main.cpp) on an emulated ESP32-C5 in the browser. The page shows the XIAO ESP32-C5 board and the serial console. The visitor sets a hostname, restarts the device and sees that the hostname is still there. The visitor installs nothing.

`www/demo.css` gives the page the look of [DevicePortal](https://github.com/atoomnetmarc/DevicePortal).

## Build and run

You need PlatformIO, Python 3 and curl.

```
./build.sh
python3 -m http.server -d dist
```

Open <http://localhost:8000>. The folder `dist` is a static site, so any web server can host it.

## How it works

| File                     | Purpose                                                                 |
| ------------------------ | ----------------------------------------------------------------------- |
| `build.sh`               | Builds the firmware, downloads the emulator and puts the site in `dist` |
| `nvs.csv`                | Example settings in the firmware image: WiFi networks and a timezone    |
| `www/main.js`            | Connects the page and the emulator                                      |
| `www/emulator-worker.js` | Runs the emulator in a web worker                                       |
| `www/settings-store.js`  | Keeps the settings in the browser                                       |
| `www/xiao.js`            | Draws the board on a canvas                                             |

The emulator is [esp-emu](https://github.com/espressif/esp-emulator) by Espressif (Apache-2.0). The firmware is the same as for the real device. PlatformIO downloads the ConfigStore and SerialCLI libraries from GitHub, so the demo does not use local changes in `src`.

The browser keeps the settings partition (NVS) of the firmware in `localStorage`, so settings survive a page reload. The page saves a changed setting within about one second. The button "Restart the device" restarts the emulated chip and keeps its flash memory. The button "Reset the demo" restores the settings from `nvs.csv`.

The networks in `nvs.csv` are made up. The firmware only lists them and does not connect to WiFi. The drawing of the board is simplified, and the firmware does not use its LED.

At each start, the console shows `NOT_FOUND` messages. They come from the Arduino `Preferences` library, which logs each setting that has no stored value. They are not errors of the demo. The message about PSRAM comes from the ESP32-C5 start code and has no effect on the demo.
