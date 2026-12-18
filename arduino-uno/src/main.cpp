#include <Arduino.h>
#include <Servo.h>
#include <SoftwareSerial.h>

Servo antenna;
SoftwareSerial nexus(10, 11);

int angle = 90;

void setup() {
    Serial.begin(115200);
    nexus.begin(9600);

    antenna.attach(9, 1000, 2000);
    antenna.write(angle);

    Serial.println("404 // SnakeNexusLab");
    Serial.println("ANTENNA CONTROLLER ONLINE");
    Serial.println("Waiting for commands...");
}

void loop() {
    if (nexus.available()) {
        int target = nexus.read();

        if (target >= 30 && target <= 150) {
            while (angle != target) {
                angle += (target > angle) ? 1 : -1;
                antenna.write(angle);
                delay(20);
            }

            Serial.print("ANTENNA ANGLE: ");
            Serial.println(angle);
        }
    }
}
