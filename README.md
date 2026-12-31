# ConfigStore

![](SerialCli-using-ConfigStore.png)

A running firmware needs one place where its settings live. ConfigStore gives you a typed store, backed by non-volatile storage (NVS), with buffers that are sized at compile time. It has a storage interface that you can replace in host tests, and an optional command adapter for SerialCLI.

## What you get

- Typed getters and setters for hostname, WiFi networks, time settings, a password hash and a session token.
- A default hostname that the app sets at boot. It applies while no hostname is stored, and it is not persisted itself. Setting an empty hostname removes the stored name.
- A `Storage` interface with string and typed methods. The core never includes a platform header.
- ESP32 and ESP8266 implementations in [`src/esp32/PreferencesStorage.h`](src/esp32/PreferencesStorage.h), [`src/esp8266/LittleFsFileStorage.h`](src/esp8266/LittleFsFileStorage.h) and [`src/esp8266/LittleFsJsonStorage.h`](src/esp8266/LittleFsJsonStorage.h). The ESP8266 headers cover one file per key and one JSON document. Other platforms supply their own header or a custom `Storage` subclass.
- An `Extension` hook for app-specific keys, so you do not duplicate the core.
- A header-only `registerConfigCommands()` adapter for any CLI with a `registerCommand({name, handler, help})` API.
- No Arduino dependency and no heap allocation in the core.

## Usage

The [`example-project`](example-project/src/main.cpp) sketch shows the `Preferences` adapter, the extension hook and the CLI registration on a seeed_xiao_esp32c5.

## Demo

Try ConfigStore in your browser: <https://atoomnetmarc.github.io/ConfigStore/>

The demo runs the example project on an emulated ESP32-C5 in your browser. See [how to build it and how it works](demo/README.md).

## Testing

Run `make test` to build and run the host tests with the system C++ compiler.

## License

[![License](https://img.shields.io/badge/License-Apache%202.0-blue.svg)](https://opensource.org/licenses/Apache-2.0)
