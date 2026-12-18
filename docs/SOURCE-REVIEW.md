# Source review — 18 December 2026

Inputs:
- WiFi-Node-Source-Review.tar.gz: 16 regular files, preserved byte-for-byte.
- The owner's terminal transcript of Antenna-Control/platformio.ini and Antenna-Control/src/main.cpp: reconstructed text (185 and 794 bytes, matching the reported sizes). Not independently hashed against the original PC files.

## Verified by inspection

- Two distinct PlatformIO environments: ESP32 ESP-IDF and Arduino Uno Arduino framework.
- ESP32 source contains AP/station networking, NAPT, SPI TFT routines, HTTPS management and outgoing UART serial writes.
- Uno source reads position bytes via SoftwareSerial and moves a servo; the command speed and allowable angle bounds are consistent with the ESP32 source.
- Source references the fixed private HTTPS address and reports commanded position, RSSI, client count, uptime and heap.
- No Arduino sensor acquisition or incoming ESP32 UART feedback found in the supplied source.
- Known private headers, certificate files and generated SDK configuration were not included in the source archive.
- Focused secret-pattern scan found no matches for common access-token/private-key patterns or simple literal credential assignments. This is not an exhaustive secret or security audit.
- Both PlatformIO INI files parsed; the ESP32 partition map and HTML embedded JavaScript were checked for basic structural/syntax consistency. No firmware compiled.

## Before public release

- [ ] Confirm redistribution rights for all original code, dependencies and assets.
- [ ] Audit authentication, TLS identity, local-only access and configuration storage.
- [ ] Replace machine-specific port assumptions with documented local settings.
- [ ] Verify complete builds and hardware behaviour on both boards.
- [ ] Validate safe movement limits, interface electrical compatibility and servo power.
- [ ] Add a configurable initial setup workflow, if desired.
- [ ] Recover or implement sensor acquisition and return telemetry when hardware requirements are known.
- [ ] Capture verified runtime results and accurately label features.

The original authentication and management source remains historical, unverified code. This package supplies no private credentials or deployable default TLS keys. Keep it private pending review.
