# Buzzer Beep

Beeps a buzzer once every second.

**Board:** ESP8266 NodeMCU

## Wiring

![Buzzer Beep wiring diagram for ESP8266 NodeMCU](./wiring.svg)

| Part | Pin on the part | Connect to |
| :--- | :--- | :--- |
| Buzzer | long leg (+) | **D1** |
| Buzzer | short leg (-) | **GND** |

Join all **GND** wires on the blue (-) line of the breadboard.

## Parts

- ESP8266 NodeMCU
- 2-leg buzzer
- Breadboard and jumper wires

## Steps

1. Unplug the USB cable. Connect the wires as in the picture.
2. Ask a mentor to check the wiring, then plug in the USB cable.
3. Open `Buzzer_Beep.ino` in Arduino IDE.
4. Choose **Tools > Board > NodeMCU 1.0 (ESP-12E Module)** and your **Port**.
5. Press **Upload**.

## What you will see

You hear a short beep every second.

## How the code works

- `tone(pin, 2000)` starts a sound.
- `noTone(pin)` stops it.

## Try it yourself

1. Beep two times, then wait 2 seconds.
2. Change 2000 to 500 or 4000 and listen.

## Not working?

- **No sound:** turn the buzzer around. The long leg (+) goes to the signal pin.
