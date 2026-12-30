# Smart Traffic Light

The light is red until a car arrives, then it turns green.

**Board:** ESP8266 NodeMCU

## Wiring

![Smart Traffic Light wiring diagram for ESP8266 NodeMCU](./wiring.svg)

| Part | Pin on the part | Connect to |
| :--- | :--- | :--- |
| Red LED | long leg (+), through a 1K resistor | **D7** |
| Red LED | short leg (-) | **GND** |
| Yellow LED | long leg (+), through a 1K resistor | **D6** |
| Yellow LED | short leg (-) | **GND** |
| Green LED | long leg (+), through a 1K resistor | **D5** |
| Green LED | short leg (-) | **GND** |
| IR Sensor | VCC | **3V3** |
| IR Sensor | OUT | **D2** |
| IR Sensor | GND | **GND** |

Join all **GND** wires on the blue (-) line of the breadboard. Join all **3V3** wires on the red (+) line.

> The pin order can be different on your sensor. Always read the names printed on it.

## Parts

- ESP8266 NodeMCU
- Red LED
- Yellow LED
- Green LED
- IR sensor
- 3 x 1K resistor
- Breadboard and jumper wires

## Steps

1. Unplug the USB cable. Connect the wires as in the picture.
2. Ask a mentor to check the wiring, then plug in the USB cable.
3. Open `Smart_Traffic_Light.ino` in Arduino IDE.
4. Choose **Tools > Board > NodeMCU 1.0 (ESP-12E Module)** and your **Port**.
5. Press **Upload**.
6. Open the Serial Monitor and choose **115200** baud.

## What you will see

The red LED is on. Hold your hand at the sensor: the light turns green for 5 seconds, then yellow, then red.

## How the code works

- Red stays on for at least 3 seconds.
- The `while` loop waits until a car comes.
- This board has fewer free pins, so it controls one road only.

## Try it yourself

1. Make green last longer.
2. Make green blink 3 times before yellow.

## Not working?

- **The light never changes:** turn the small screw on the IR sensor until its light reacts to your hand.
- **An LED does not light:** turn it around. The long leg goes to the resistor.
