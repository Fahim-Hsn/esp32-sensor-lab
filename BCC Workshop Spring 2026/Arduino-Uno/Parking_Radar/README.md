# Parking Radar

Like the sensor behind a car: the closer the object, the faster the beep.

**Board:** Arduino Uno

## Wiring

![Parking Radar wiring diagram for Arduino Uno](./wiring.svg)

| Part | Pin on the part | Connect to |
| :--- | :--- | :--- |
| Green LED | long leg (+), through a 1K resistor | **5** |
| Green LED | short leg (-) | **GND** |
| Yellow LED | long leg (+), through a 1K resistor | **6** |
| Yellow LED | short leg (-) | **GND** |
| Red LED | long leg (+), through a 1K resistor | **7** |
| Red LED | short leg (-) | **GND** |
| Buzzer | long leg (+) | **8** |
| Buzzer | short leg (-) | **GND** |
| Ultrasonic Sensor | VCC | **5V** |
| Ultrasonic Sensor | TRIG | **9** |
| Ultrasonic Sensor | ECHO | **10** |
| Ultrasonic Sensor | GND | **GND** |

Join all **GND** wires on the blue (-) line of the breadboard. Join all **5V** wires on the red (+) line.

## Parts

- Arduino Uno
- Green LED
- Yellow LED
- Red LED
- Active buzzer (TMB12A05)
- HC-SR04 ultrasonic sensor
- 3 x 1K resistor
- Breadboard and jumper wires

## Steps

1. Unplug the USB cable. Connect the wires as in the picture.
2. Ask a mentor to check the wiring, then plug in the USB cable.
3. Open `Parking_Radar.ino` in Arduino IDE.
4. Choose **Tools > Board > Arduino Uno** and your **Port**.
5. Press **Upload**.
6. Open the Serial Monitor and choose **9600** baud.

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
