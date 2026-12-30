# Ultrasonic Distance

Measures the distance to an object in cm.

**Board:** ESP8266 NodeMCU

## Wiring

![Ultrasonic Distance wiring diagram for ESP8266 NodeMCU](./wiring.svg)

| Part | Pin on the part | Connect to |
| :--- | :--- | :--- |
| Ultrasonic Sensor | VCC | **VIN (5V)** |
| Ultrasonic Sensor | TRIG | **D0** |
| Ultrasonic Sensor | GND | **GND** |
| Ultrasonic Sensor | ECHO | Voltage Divider IN |
| Voltage Divider | IN | Ultrasonic Sensor ECHO |
| Voltage Divider | OUT | **D2** |
| Voltage Divider | GND | **GND** |

Join all **GND** wires on the blue (-) line of the breadboard.

**Voltage divider:** this sensor can send 5V, but the ESP8266 pin accepts only 3.3V. Three 1K resistors make it safe. Do not skip them.

> On some NodeMCU boards VIN does not give 5V from USB. Then use the pin named **VU**.

## Parts

- ESP8266 NodeMCU
- HC-SR04 ultrasonic sensor
- 3 x 1K resistor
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

- **Always 0.00:** check TRIG, ECHO, 5V and GND.
