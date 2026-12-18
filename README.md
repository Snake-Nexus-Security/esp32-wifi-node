# Snake Nexus Wi-Fi Node

**Dual-microcontroller networking and antenna-control prototype**

Snake Nexus Security (Pty) Ltd · Development source snapshot

A local network extender and embedded status/control interface built around an ESP32 and a separate Arduino Uno controller. The project demonstrates embedded networking, a TFT user interface, local HTTPS administration, and UART-connected servo position control.

## Current source

| Component | Implementation |
| --- | --- |
| Network node | ESP32, ESP-IDF, PlatformIO; AP + station mode and NAPT |
| Display | SPI TFT driver and boot/status UI |
| Management | Local HTTPS dashboard with administrator authentication logic |
| Antenna controller | Arduino Uno, Arduino framework, Servo and SoftwareSerial |
| Controller link | ESP32 sends single-byte position commands at 9600 baud; Uno receives and moves the servo |
| Feedback | Debug output on Uno's separate hardware serial port; no ESP32 return telemetry in this snapshot |

The local dashboard address referenced by the original ESP32 source is **https://192.168.4.1/**. It is a private-network address, not a publicly reachable website. The configurable local address and first-run setup wizard remain planned features.

## Project layout

```
esp32/          Original ESP-IDF PlatformIO project
arduino-uno/    Original Arduino Uno code reconstructed from the supplied terminal transcript
docs/          Architecture, local setup and review notes
scripts/       Read-only source integrity checker
```

## Development status

The owner previously reported a working Wi-Fi extender prototype. The two controller source implementations agree on their serial command encoding and accepted angle bounds. This packaging review did not build, flash or physically test either device.

Sensor acquisition, measured antenna angle feedback, return UART telemetry, automatic antenna optimisation and a user-configurable setup wizard are not implemented in the supplied source. The dashboard reports commanded antenna angle rather than measured position.

## Configuration and validation

See [local configuration notes](docs/LOCAL-CONFIGURATION.md) before attempting a build. Personal Wi-Fi settings, administrator credentials and TLS keys must be supplied privately by each owner. No deployable default credentials or shared device certificates are included.

```bash
python3 scripts/check_source.py
```

The check validates file integrity and basic project metadata without building or running any firmware.

## Contact

- Company: Snake Nexus Security (Pty) Ltd, South Africa
- Website: https://snakenexussecurity.netlify.app/
- Email: snakenexusdev@gmail.com
- GitHub: https://github.com/Snake-Nexus-Security

Development preview only. Licensing and redistribution terms require owner review; no open-source license is asserted.
