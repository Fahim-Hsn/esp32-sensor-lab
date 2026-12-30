# Buzzer Beep

Beeps a buzzer once every second.

**Board:** ESP32

## Wiring

![Buzzer Beep wiring diagram for ESP32](./wiring.svg)

| Part | Pin on the part | Connect to |
| :--- | :--- | :--- |
| Buzzer | long leg (+) | **D23** |
| Buzzer | short leg (-) | **GND** |

Join all **GND** wires on the blue (-) line of the breadboard.

> The board says **D23**, the code says **23**. It is the same pin.

## Parts

- ESP32
- Active buzzer (TMB12A05)
- Breadboard and jumper wires

## Steps

1. Unplug the USB cable. Connect the wires as in the picture.
2. Ask a mentor to check the wiring, then plug in the USB cable.
3. Open `Buzzer_Beep.ino` in Arduino IDE.
4. Choose **Tools > Board > ESP32 Dev Module** and your **Port**.
5. Press **Upload**. If it stops at "Connecting...", hold the BOOT button.

## What you will see

You hear a loud beep every second.

## How the code works

- This is an **active buzzer**. It makes its own sound, so it only needs power.
- `HIGH` gives power: sound on. `LOW` stops the power: sound off.
- It is the same code as LED Blink.

## Try it yourself

1. Beep two times, then wait 2 seconds.
2. Make it beep faster by changing the two `delay` values.

## Not working?

- **No sound:** turn the buzzer around. The long leg is +, and a + is printed on the buzzer. It goes to the signal pin.
- **Weak sound:** use `digitalWrite`, not `tone()`. `tone()` is only for passive buzzers.
