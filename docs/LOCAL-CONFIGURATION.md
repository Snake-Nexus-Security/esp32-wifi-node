# Local configuration — not a ready-to-flash release

Both projects use PlatformIO. The ESP32 environment declares esp32dev with ESP-IDF; the Uno declares uno with the Arduino framework and Servo dependency. Their original upload/monitor paths are machine-specific and must be checked against the actual device before attempting any upload. The supplied version constraints are not pinned, so reproducibility across toolchain releases has not been established.

## Required private inputs

The original ESP32 build references two header files and a TLS certificate/private key pair, which were intentionally excluded.

| Local input | Purpose |
| --- | --- |
| esp32/include/wifi_config.h | Owner's upstream router and local AP configuration |
| esp32/include/admin_config.h | Owner's local admin credentials |
| esp32/certs/server.crt | Device-specific TLS certificate |
| esp32/certs/server.key | Matching private key, never publish or share |

The example headers list the expected identifiers without live credentials. They are deliberately unusable as supplied: follow the comments and create private copies only on the owner's development machine. Remove the deliberate #error line from each private copy only after replacing its placeholder values. Use a device-specific TLS identity appropriate to the chosen management address. Do not reuse a published default certificate/private key or expose the management interface to the internet.

The original fixed management address is https://192.168.4.1/. The source currently assumes a local AP network. Selecting a different address requires coordinated changes to local address configuration, management access restrictions, DHCP and TLS identity, plus tests ensuring that the local management surface remains local. A first-run wizard is planned, not available in this snapshot.

## Build readiness

The checkout is intentionally incomplete without the owner's local configuration and certificate files. No build or flash operation was executed in this review. Use an isolated development network for validation. Check the actual hardware and verify a clean build, local access policy and all advertised functionality before deploying.

Do not upload private headers, keys, wireless passwords, raw device dumps, generated toolchain directories or compiled firmware.
