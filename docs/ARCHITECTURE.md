# Architecture

The ESP32 runs the local AP/station network and NAPT forwarding, a custom TFT interface and an HTTPS management interface. It sends position commands to a separate Arduino Uno, which uses the Arduino Servo and SoftwareSerial libraries. The original projects retain their individual PlatformIO configurations.

```
Local client -> ESP32 local HTTPS dashboard
                  |-- TFT status display
                  |-- Wi-Fi AP/station network forwarding
                  +-- UART position command -> Arduino Uno -> servo
```

The ESP32 and Uno source use matching 9600-baud single-byte commands and accept position values from 30 to 150 degrees. The Uno starts at 90 degrees and steps to the requested command. Its debug messages are separate from the ESP32 command link. No physical angle measurement, acknowledgement or sensor reading is returned to the ESP32 in these files.

The web dashboard source requests network and system status and provides a local antenna-control interface. The status fields include connection state, RSSI, client count, uptime, free heap and commanded angle. Those fields must not be described as sensor feedback.

Before future electrical integration, verify interface voltage compatibility, grounding, servo power and mechanical movement limits for the exact hardware. No wiring changes or servo movements were performed as part of this review.
