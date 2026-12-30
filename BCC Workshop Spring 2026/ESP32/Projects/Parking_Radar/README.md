# Parking Radar

Like the sensor behind a car: the closer the object, the faster the beep.

**Board:** ESP32

## Wiring

![Parking Radar wiring diagram for ESP32](./wiring.svg)

| Part | Pin on the part | Connect to |
| :--- | :--- | :--- |
| Buzzer | long leg (+) | **D23** |
| Buzzer | short leg (-) | **GND** |
| Ultrasonic Sensor | VCC | **VIN (5V)** |
| Ultrasonic Sensor | TRIG | **D5** |
| Ultrasonic Sensor | GND | **GND** |
| Ultrasonic Sensor | ECHO | Voltage Divider IN |
| Voltage Divider | IN | Ultrasonic Sensor ECHO |
| Voltage Divider | OUT | **D18** |
| Voltage Divider | GND | **GND** |
| Green LED | long leg (+), through a 1K resistor | **D25** |
| Green LED | short leg (-) | **GND** |
| Yellow LED | long leg (+), through a 1K resistor | **D26** |
| Yellow LED | short leg (-) | **GND** |
| Red LED | long leg (+), through a 1K resistor | **D27** |
| Red LED | short leg (-) | **GND** |

Join all **GND** wires on the blue (-) line of the breadboard.

> The board says **D5**, the code says **5**. It is the same pin.

**Voltage divider:** this sensor can send 5V, but the ESP32 pin accepts only 3.3V. Three 1K resistors make it safe. Do not skip them.

## Parts

- ESP32
- 2-leg buzzer
- HC-SR04 ultrasonic sensor
- Green LED
- Yellow LED
- Red LED
- 6 x 1K resistor
- Breadboard and jumper wires

## Steps

1. Unplug the USB cable. Connect the wires as in the picture.
2. Ask a mentor to check the wiring, then plug in the USB cable.
3. Open `Parking_Radar.ino` in Arduino IDE.
4. Choose **Tools > Board > ESP32 Dev Module** and your **Port**.
5. Press **Upload**. If it stops at "Connecting...", hold the BOOT button.
6. Open the Serial Monitor and choose **115200** baud.

## What you will see

Move a book slowly toward the sensor. Green (more than 50 cm), then yellow with a slow beep (20 to 50 cm), then red with a fast beep (less than 20 cm).

## How the code works

- `readDistance()` measures the distance in cm.
- `if / else if / else` chooses the LED for that distance.
- A shorter wait between beeps sounds more urgent.

## Try it yourself

1. Change 50 and 20 to your own distances.
2. Add a third step: a very fast beep under 8 cm.

## Not working?

- **Distance is always 0:** check TRIG, ECHO, 5V and GND.
- **An LED does not light:** turn it around. The long leg goes to the resistor.
