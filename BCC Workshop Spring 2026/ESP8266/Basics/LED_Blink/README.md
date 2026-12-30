# LED Blink

Turns an LED on and off, again and again.

**Board:** ESP8266 NodeMCU

## Wiring

![LED Blink wiring diagram for ESP8266 NodeMCU](./wiring.svg)

| Part | Pin on the part | Connect to |
| :--- | :--- | :--- |
| LED | long leg (+), through a 1K resistor | **D5** |
| LED | short leg (-) | **GND** |

Join all **GND** wires on the blue (-) line of the breadboard.

## Parts

- ESP8266 NodeMCU
- Green LED
- 1 x 1K resistor
- Breadboard and jumper wires

## Steps

1. Unplug the USB cable. Connect the wires as in the picture.
2. Ask a mentor to check the wiring, then plug in the USB cable.
3. Open `LED_Blink.ino` in Arduino IDE.
4. Choose **Tools > Board > NodeMCU 1.0 (ESP-12E Module)** and your **Port**.
5. Press **Upload**.

## What you will see

The LED is on for 1 second, then off for 1 second.

## How the code works

- `setup()` runs once. `loop()` runs again and again.
- `HIGH` turns the pin on, `LOW` turns it off.
- `delay(1000)` waits 1000 milliseconds = 1 second.

## Try it yourself

1. Make it blink faster.
2. Add a second LED and blink them one after the other.

## Not working?

- **LED does not light:** turn the LED around. The long leg goes to the resistor.
