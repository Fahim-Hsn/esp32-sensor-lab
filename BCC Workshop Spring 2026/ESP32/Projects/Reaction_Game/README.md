# Reaction Game

Two players. When the yellow LED turns on, the fastest hand wins.

**Board:** ESP32

## Wiring

![Reaction Game wiring diagram for ESP32](./wiring.svg)

| Part | Pin on the part | Connect to |
| :--- | :--- | :--- |
| Buzzer | long leg (+) | **D23** |
| Buzzer | short leg (-) | **GND** |
| IR Sensor (Player 1) | VCC | **3V3** |
| IR Sensor (Player 1) | OUT | **D32** |
| IR Sensor (Player 1) | GND | **GND** |
| IR Sensor (Player 2) | VCC | **3V3** |
| IR Sensor (Player 2) | OUT | **D33** |
| IR Sensor (Player 2) | GND | **GND** |
| Green (Player 1) | long leg (+), through a 1K resistor | **D25** |
| Green (Player 1) | short leg (-) | **GND** |
| Yellow (GO) | long leg (+), through a 1K resistor | **D26** |
| Yellow (GO) | short leg (-) | **GND** |
| Red (Player 2) | long leg (+), through a 1K resistor | **D27** |
| Red (Player 2) | short leg (-) | **GND** |

Join all **GND** wires on the blue (-) line of the breadboard. Join all **3V3** wires on the red (+) line.

> The board says **D32**, the code says **32**. It is the same pin.

> The pin order can be different on your sensor. Always read the names printed on it.

## Parts

- ESP32
- Active buzzer (TMB12A05)
- 2 x IR sensor
- Green LED
- Yellow LED
- Red LED
- 3 x 1K resistor
- Breadboard and jumper wires

## Steps

1. Unplug the USB cable. Connect the wires as in the picture.
2. Ask a mentor to check the wiring, then plug in the USB cable.
3. Open `Reaction_Game.ino` in Arduino IDE.
4. Choose **Tools > Board > ESP32 Dev Module** and your **Port**.
5. Press **Upload**. If it stops at "Connecting...", hold the BOOT button.
6. Open the Serial Monitor and choose **115200** baud.

## What you will see

Keep your hands away. When the yellow LED turns on, cover your sensor. The winner's LED turns on.

## How the code works

- `random(2000, 5000)` picks a waiting time that nobody can guess.
- The `while` loop waits until one of the sensors sees a hand.
- `if / else` finds the winner.

## Try it yourself

1. Use `millis()` to print the reaction time.
2. Keep the score. The first player with 3 points wins.
3. Give the point to the other player if someone moves too early.

## Not working?

- **One player always wins at once:** turn the small screw on that IR sensor until its light goes off.
