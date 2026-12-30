# IR Sensor

The LED turns on when something is close to the sensor.

**Board:** ESP8266 NodeMCU

## Wiring

![IR Sensor wiring diagram for ESP8266 NodeMCU](./wiring.svg)

| Part | Pin on the part | Connect to |
| :--- | :--- | :--- |
| LED | long leg (+), through a 1K resistor | **D5** |
| LED | short leg (-) | **GND** |
| IR Sensor | VCC | **3V3** |
| IR Sensor | OUT | **D2** |
| IR Sensor | GND | **GND** |

Join all **GND** wires on the blue (-) line of the breadboard. Join all **3V3** wires on the red (+) line.

> The pin order can be different on your sensor. Always read the names printed on it.

## Parts

- ESP8266 NodeMCU
- Green LED
- IR sensor
- 1 x 1K resistor
- Breadboard and jumper wires

## Steps

1. Unplug the USB cable. Connect the wires as in the picture.
2. Ask a mentor to check the wiring, then plug in the USB cable.
3. Open `IR_Sensor.ino` in Arduino IDE.
4. Choose **Tools > Board > NodeMCU 1.0 (ESP-12E Module)** and your **Port**.
5. Press **Upload**.
6. Open the Serial Monitor and choose **115200** baud.

## What you will see

Put your hand in front of the sensor. The LED turns on and the Serial Monitor says "Object detected".

## How the code works

- The sensor sends out invisible infrared light.
- If the light bounces back from an object, OUT becomes `LOW`.
- `if` checks the value and turns the LED on or off.

## Try it yourself

1. Add a buzzer that sounds when an object is detected.
2. Count the objects and print the number.

## Not working?

- **Always or never detects:** slowly turn the small screw on the sensor.
