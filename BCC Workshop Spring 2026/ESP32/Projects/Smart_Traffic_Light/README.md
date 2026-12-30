# Smart Traffic Light

Two roads. A road gets green when a car is waiting there.

**Board:** ESP32

## Wiring

![Smart Traffic Light wiring diagram for ESP32](./wiring.svg)

| Part | Pin on the part | Connect to |
| :--- | :--- | :--- |
| IR Sensor (Road A) | VCC | **3V3** |
| IR Sensor (Road A) | OUT | **D32** |
| IR Sensor (Road A) | GND | **GND** |
| Green A | long leg (+), through a 1K resistor | **D25** |
| Green A | short leg (-) | **GND** |
| Yellow A | long leg (+), through a 1K resistor | **D26** |
| Yellow A | short leg (-) | **GND** |
| Red A | long leg (+), through a 1K resistor | **D27** |
| Red A | short leg (-) | **GND** |
| IR Sensor (Road B) | VCC | **3V3** |
| IR Sensor (Road B) | OUT | **D33** |
| IR Sensor (Road B) | GND | **GND** |
| Green B | long leg (+), through a 1K resistor | **RX2** |
| Green B | short leg (-) | **GND** |
| Yellow B | long leg (+), through a 1K resistor | **TX2** |
| Yellow B | short leg (-) | **GND** |
| Red B | long leg (+), through a 1K resistor | **D19** |
| Red B | short leg (-) | **GND** |

Join all **GND** wires on the blue (-) line of the breadboard. Join all **3V3** wires on the red (+) line.

> The board says **D32**, the code says **32**. It is the same pin. **RX2** is 16 and **TX2** is 17.

> The pin order can be different on your sensor. Always read the names printed on it.

## Parts

- ESP32
- 2 x IR sensor
- 2 x Green LED
- 2 x Yellow LED
- 2 x Red LED
- 6 x 1K resistor
- Breadboard and jumper wires

## Steps

1. Unplug the USB cable. Connect the wires as in the picture.
2. Ask a mentor to check the wiring, then plug in the USB cable.
3. Open `Smart_Traffic_Light.ino` in Arduino IDE.
4. Choose **Tools > Board > ESP32 Dev Module** and your **Port**.
5. Press **Upload**. If it stops at "Connecting...", hold the BOOT button.
6. Open the Serial Monitor and choose **115200** baud.

## What you will see

Road A starts green. Hold your hand at the Road B sensor: Road A turns yellow, then red, and Road B gets green.

## How the code works

- A road stays green for at least 3 seconds.
- The `while` loop waits until a car comes to the other road.
- Both roads are red for half a second in between, for safety.

## Try it yourself

1. Make green last longer.
2. Make green blink 3 times before yellow.

## Not working?

- **The light never changes:** turn the small screw on the IR sensor until its light reacts to your hand.
- **An LED does not light:** turn it around. The long leg goes to the resistor.
