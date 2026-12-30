# Ultrasonic Distance

Measures the distance to an object in cm.

**Board:** ESP8266 NodeMCU

## Wiring

![Ultrasonic Distance wiring diagram for ESP8266 NodeMCU](./wiring.svg)

| Part | Pin on the part | Connect to |
| :--- | :--- | :--- |
| Ultrasonic Sensor | VCC | **3V3** |
| Ultrasonic Sensor | TRIG | **D0** |
| Ultrasonic Sensor | ECHO | **D2** |
| Ultrasonic Sensor | GND | **GND** |

Join all **GND** wires on the blue (-) line of the breadboard. Join all **3V3** wires on the red (+) line.

**Ultrasonic sensor:** connect VCC to **3V3**, not to VIN or 5V. With 3V3 the ECHO pin is safe for the board, so no resistors are needed.

## Parts

- ESP8266 NodeMCU
- HC-SR04 ultrasonic sensor
- Breadboard and jumper wires

## Steps

1. Unplug the USB cable. Connect the wires as in the picture.
2. Ask a mentor to check the wiring, then plug in the USB cable.
3. Open `Ultrasonic_Distance.ino` in Arduino IDE.
4. Choose **Tools > Board > NodeMCU 1.0 (ESP-12E Module)** and your **Port**.
5. Press **Upload**.
6. Open the Serial Monitor and choose **115200** baud.

## What you will see

Move a book in front of the sensor. The distance changes in the Serial Monitor.

## How the code works

- TRIG sends a sound that we cannot hear.
- ECHO tells us how long the sound took to come back.
- `distance = time * 0.0343 / 2`. Sound travels 0.0343 cm in one microsecond.

## Try it yourself

1. Turn on an LED when the distance is less than 10 cm.
2. Print the distance in inches (1 inch = 2.54 cm).

## Not working?

- **Always 0.00:** check TRIG, ECHO, 3V3 and GND.
