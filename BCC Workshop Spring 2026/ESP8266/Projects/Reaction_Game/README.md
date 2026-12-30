# Reaction Game

Two players. When the yellow LED turns on, the fastest hand wins.

**Board:** ESP8266 NodeMCU

## Wiring

![Reaction Game wiring diagram for ESP8266 NodeMCU](./wiring.svg)

| Part | Pin on the part | Connect to |
| :--- | :--- | :--- |
| Red (Player 2) | long leg (+), through a 1K resistor | **D7** |
| Red (Player 2) | short leg (-) | **GND** |
| Yellow (GO) | long leg (+), through a 1K resistor | **D6** |
| Yellow (GO) | short leg (-) | **GND** |
| Green (Player 1) | long leg (+), through a 1K resistor | **D5** |
| Green (Player 1) | short leg (-) | **GND** |
| IR Sensor (Player 1) | VCC | **3V3** |
| IR Sensor (Player 1) | OUT | **D2** |
| IR Sensor (Player 1) | GND | **GND** |
| Buzzer | long leg (+) | **D1** |
| Buzzer | short leg (-) | **GND** |
| IR Sensor (Player 2) | VCC | **3V3** |
| IR Sensor (Player 2) | OUT | **D0** |
| IR Sensor (Player 2) | GND | **GND** |

Join all **GND** wires on the blue (-) line of the breadboard. Join all **3V3** wires on the red (+) line.

> The pin order can be different on your sensor. Always read the names printed on it.

## Parts

- ESP8266 NodeMCU
- Red LED
- Yellow LED
- Green LED
- 2 x IR sensor
- Active buzzer (TMB12A05)
- 3 x 1K resistor
- Breadboard and jumper wires

## Steps

1. Unplug the USB cable. Connect the wires as in the picture.
2. Ask a mentor to check the wiring, then plug in the USB cable.
3. Open `Reaction_Game.ino` in Arduino IDE.
4. Choose **Tools > Board > NodeMCU 1.0 (ESP-12E Module)** and your **Port**.
5. Press **Upload**.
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
