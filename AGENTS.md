# AGENTS.md

## Project overview

RFLink is an Arduino/PlatformIO firmware gateway for receiving and decoding
433 MHz OOK RF signals and sending RFLink messages over serial, MQTT, and an
optional OLED display. The project supports ESP32, Arduino Uno, and Arduino
Mega targets. ESP8266 support remains in the source and documentation, but the
current `platformio.ini` enables ESP32 and AVR environments.

The main entry point is `RFLink/RFLink.ino`. Source modules use numbered
prefixes:

- `1_Radio*`: radio pins, receive/transmit mode, and hardware timing.
- `2_Signal*`: signal capture and raw timing processing.
- `3_Serial*`: serial input and RFLink command handling.
- `4_Display*`: shared text buffers and display/message formatting.
- `5_Plugin*`: receive and transmit plugin registration and dispatch.
- `6_WiFi_MQTT*` and `6_Credentials.h`: ESP Wi-Fi/MQTT configuration.
- `7_Utils*`: shared utility functions.
- `8_OLED*`: optional OLED output.
- `RFLink/Plugins/Plugin_NNN.c`: protocol decoder and transmitter implementations.
- `RFLink/EverBlu/`: EverBlu meter integration.

Run all repository commands from the repository root.

## Setup

Install PlatformIO Core or PlatformIO IDE. PlatformIO is the source of truth for
toolchains, boards, Arduino framework versions, libraries, and build flags.

The configured environments are:

- `doitESP32`: ESP32, Arduino framework, PubSubClient, MQTT enabled.
- `arduino_uno`: Arduino AVR Uno, serial-only, optimized plugin set.
- `arduino_mega`: Arduino AVR Mega, serial-only.

The ESP8266 environments in `platformio.ini` are present as commented examples.
Do not enable them as an incidental change unless the board-specific work is
the goal.

Dependencies are managed by `platformio.ini`; do not hand-edit downloaded
libraries in `.pio/`. `PubSubClient` is the only explicit ESP library dependency
and is resolved through PlatformIO.

On this Windows machine, `pio` is not guaranteed to be on `PATH`. If installed
normally, use the PlatformIO executable explicitly:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -e arduino_uno
```

If `pio` is available, the shorter equivalent is `pio run -e arduino_uno`.

## Build and upload

Build every environment while changing shared radio, signal, display, or plugin
dispatch code:

```powershell
pio run
```

Build one target:

```powershell
pio run -e arduino_uno
pio run -e arduino_mega
pio run -e doitESP32
```

Upload after selecting the target:

```powershell
pio run -e arduino_uno -t upload
pio run -e arduino_mega -t upload
pio run -e doitESP32 -t upload
```

Serial monitor settings are 57600 baud for AVR targets and 921600 baud for ESP32.
To monitor the selected target:

```powershell
pio device monitor -e arduino_uno
pio device monitor -e arduino_mega
pio device monitor -e doitESP32
```

Set `upload_port` in `platformio.ini` or pass an upload port as needed. Do not
commit machine-specific COM ports or credentials.

The AVR Uno build writes `firmware.map` through the linker flags in
`platformio.ini`. Generated PlatformIO and build artifacts belong in `.pio/` and
must not be committed.

## Testing and validation

There is no configured unit-test framework, test directory, or CI workflow.
Testing is primarily target compilation and hardware validation.

For a source change:

1. Build the smallest directly affected target.
2. For shared code, build all three configured environments.
3. Confirm no new compiler warnings or linker/flash-size regressions are
   introduced.
4. When hardware is available, exercise receive, serial output, and transmit
   paths on the relevant board. Validate ESP MQTT separately.

There is no standard automated test command. Do not claim tests passed unless
they were actually run.

Useful warning-focused commands:

```powershell
pio run -e arduino_uno
pio run -e arduino_mega
pio run -e doitESP32
```

Use `pio run -e <environment> -t clean` before a clean rebuild only when a stale
build is suspected.

## Plugin development

Receive protocol implementations are in `RFLink/Plugins/Plugin_NNN.c`.
Enable/disable protocol plugins in:

- `RFLink/Plugins/_Plugin_Config_01.h` for ESP and Mega builds.
- `RFLink/Plugins/_Plugin_Config_01_uno.h` for AVR Uno builds.

Plugin dispatch includes source files from `RFLink/5_Plugin.cpp` and registers
functions through `PluginPtr`, `PluginTXPtr`, and related arrays. Preserve those
registration patterns and the existing receive/transmit function signatures.
Keep `PLUGIN_001` enabled because it handles oversized packets and is explicitly
required by the project.

When adding or changing a plugin:

- Match the existing plugin number in the file name, include, configuration,
  receive registration, and transmit registration.
- Keep timing-sensitive code isolated and avoid floating-point or heap-heavy
  work on Uno.
- Keep raw packet parsing and RFLink output formatting compatible with existing
  serial/MQTT consumers.
- Update both configuration headers when the plugin should be available on Uno
  and the general targets.
- Build Uno as a memory and AVR-compatibility check even if the plugin is only
  intended for ESP.

Do not remove or rename `PLUGIN_MAX` or `PLUGIN_TX_MAX` without reviewing every
registration loop and plugin include in `RFLink/5_Plugin.cpp`.

## Code style

- Source is Arduino C/C++ with `.ino`, `.cpp`, `.h`, and protocol plugins as
  `.c`.
- Follow the surrounding file's style; the codebase commonly uses 4-space
  indentation, descriptive macros, and `//` section banners.
- Preserve `PROGMEM`/flash-conscious behavior and avoid unnecessary `String`
  allocation on AVR targets.
- Use Arduino types and constants (`boolean`, `byte`, `uint8_t`, `String`) in
  existing APIs rather than introducing unrelated abstractions.
- Keep hardware pin definitions in `RFLink/1_Radio.h` and feature macros in
  `RFLink/RFLink.h` or the appropriate platform headers.
- Preserve conditional compilation for `ESP32`, `ESP8266`,
  `__AVR_ATmega328P__`, and `__AVR_ATmega2560__`.
- Preserve preprocessor guards and plugin `#ifdef`/`#endif` pairs.
- Avoid unrelated formatting changes in legacy files.

## Feature and configuration conventions

Core feature macros are in `RFLink/RFLink.h`:

- `SERIAL_ENABLED` is enabled for serial RFLink output.
- `MQTT_ENABLED` is enabled only for ESP32/ESP8266 targets.
- `OLED_ENABLED` is commented out by default.
- RF debug flags are disabled by default.

Wi-Fi and MQTT secrets belong in `RFLink/6_Credentials.h`. That file currently
contains placeholders and must not be populated with real credentials. Review
the ignore rules before adding or renaming secret-bearing files. Never print,
log, or commit passwords, certificates, tokens, or personal network addresses.

Board pins are platform-specific and should remain in `RFLink/1_Radio.h`. If
pin behavior changes, verify receiver/transmitter power, data, and ground
connections and update `README.md` only when the public hardware guidance also
changes.

## Output format and compatibility

RFLink protocol events are accumulated in `pbuffer` and delivered by
`sendMsg()` in `RFLink.ino`. Output is written to serial, MQTT, and OLED
depending on compile-time features.

Preserve:

- Existing RFLink message syntax and newline/termination behavior.
- Calls and semantics of `display_*` helpers.
- MQTT topic and last-will behavior.
- Plugin state and description behavior.
- Debug plugin behavior and preprocessor defaults.

Hardware timing, timing thresholds, and ISR/radio state transitions are
sensitive. Make timing changes narrowly and document the measured reason.

## Debugging

- Open `RFLink/RFLink.h` to enable `RFDebug`, `QRFDebug`, `RFUDebug`, or
  `QRFUDebug` in a local change only.
- Use plugin 001 for raw RF debugging and plugin 254 for unsupported decoded
  packet debugging.
- Start with the Uno or Mega serial monitor to isolate protocol parsing from
  ESP Wi-Fi/MQTT behavior.
- For ESP issues, verify `MQTT_ENABLED`, MQTT credentials, topics, serial baud,
  and Wi-Fi network configuration separately.
- For radio issues, verify board pin definitions in `RFLink/1_Radio.h`, receiver
 /transmitter power, and the target environment.
- If a plugin compiles but does not decode events, compare raw debug output
  against the timing assumptions inside that plugin.

## Pull requests

- Keep changes focused to one board, protocol, or shared subsystem.
- In the description, list the environments built and hardware tests performed.
- For protocol changes, include the RFLink device/message example and, if
  possible, multiple captured timing samples.
- For pin, Wi-Fi, MQTT, or feature-macro changes, state all affected
  environments and defaults.
- Do not commit secrets, personal COM ports, generated `.pio/` files, or
  machine-specific local configuration.
- Before submission, run the smallest relevant build and all three configured
  environment builds for shared code.
