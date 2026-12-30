# Flame Sensor

The red LED turns on when the sensor sees fire.

**Board:** ESP32

## Wiring

![Flame Sensor wiring diagram for ESP32](./wiring.svg)

| Part | Pin on the part | Connect to |
| :--- | :--- | :--- |
| Flame Sensor | VCC | **3V3** |
| Flame Sensor | DO | **D32** |
| Flame Sensor | GND | **GND** |
| Red LED | long leg (+), through a 1K resistor | **D27** |
| Red LED | short leg (-) | **GND** |

Join all **GND** wires on the blue (-) line of the breadboard. Join all **3V3** wires on the red (+) line.

> The board says **D32**, the code says **32**. It is the same pin.

> The pin order can be different on your sensor. Always read the names printed on it.

## Parts

- ESP32
- Flame sensor
- Red LED
- 1 x 1K resistor
- Breadboard and jumper wires

## Steps

1. Unplug the USB cable. Connect the wires as in the picture.
2. Ask a mentor to check the wiring, then plug in the USB cable.
3. Open `Flame_Sensor.ino` in Arduino IDE.
4. Choose **Tools > Board > ESP32 Dev Module** and your **Port**.
5. Press **Upload**. If it stops at "Connecting...", hold the BOOT button.
6. Open the Serial Monitor and choose **115200** baud.

## What you will see

A mentor shows a small flame. The red LED turns on and the Serial Monitor says "FIRE!".

> [!WARNING]
> Only a mentor uses the lighter, at least 20 cm from the sensor. Keep paper and hand sanitizer away from the flame.

## How the code works

- Fire gives off infrared light that we cannot see.
- When the sensor sees that light, DO becomes `LOW`.

## Try it yourself

1. Add a buzzer that sounds when there is fire.
2. Add a green LED that is on when it is safe.

## Not working?

- **Says FIRE without fire:** keep it away from sunlight, or turn the small screw on the sensor.
