# Visitor Counter

Counts how many people are inside a room and shows it on an OLED.

**Board:** ESP32

## Wiring

![Visitor Counter wiring diagram for ESP32](./wiring.svg)

| Part | Pin on the part | Connect to |
| :--- | :--- | :--- |
| OLED Display | VCC | **3V3** |
| OLED Display | SDA | **D21** |
| OLED Display | SCL | **D22** |
| OLED Display | GND | **GND** |
| IR Sensor (Entry) | VCC | **3V3** |
| IR Sensor (Entry) | OUT | **D32** |
| IR Sensor (Entry) | GND | **GND** |
| IR Sensor (Exit) | VCC | **3V3** |
| IR Sensor (Exit) | OUT | **D33** |
| IR Sensor (Exit) | GND | **GND** |

Join all **GND** wires on the blue (-) line of the breadboard. Join all **3V3** wires on the red (+) line.

> The board says **D32**, the code says **32**. It is the same pin.

> The pin order can be different on your sensor. Always read the names printed on it.

## Parts

- ESP32
- 1.3 inch OLED display
- 2 x IR sensor
- Breadboard and jumper wires

## Steps

1. Install the **U8g2** library: **Tools > Manage Libraries**, search `U8g2`.
2. Unplug the USB cable. Connect the wires as in the picture.
3. Ask a mentor to check the wiring, then plug in the USB cable.
4. Open `Visitor_Counter.ino` in Arduino IDE.
5. Choose **Tools > Board > ESP32 Dev Module** and your **Port**.
6. Press **Upload**. If it stops at "Connecting...", hold the BOOT button.
7. Open the Serial Monitor and choose **115200** baud.

## What you will see

Move your hand past the Entry sensor: the number goes up. Move it past the Exit sensor: the number goes down.

## How the code works

- `people` is a normal `int` variable. Entry adds 1 and Exit subtracts 1.
- The `while` loop waits until the person has passed. Without it, one person would be counted many times.
- `if (people > 0)` keeps the number from going below zero.

## Try it yourself

1. Show "FULL" when 5 people are inside.
2. Turn on an LED when at least one person is inside.
3. Harder: use both sensors at one door and find out the direction.

## Not working?

- **OLED is blank:** check SDA and SCL. The count is also in the Serial Monitor. For a 0.96 inch OLED, change `SH1106` to `SSD1306` in the code.
- **Counts by itself:** slowly turn the small screw on the IR sensor.
