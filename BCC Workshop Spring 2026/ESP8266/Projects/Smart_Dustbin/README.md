# Smart Dustbin

Shows on your phone how full the dustbin is.

**Board:** ESP8266 NodeMCU

## Wiring

![Smart Dustbin wiring diagram for ESP8266 NodeMCU](./wiring.svg)

| Part | Pin on the part | Connect to |
| :--- | :--- | :--- |
| Red LED | long leg (+), through a 1K resistor | **D7** |
| Red LED | short leg (-) | **GND** |
| Yellow LED | long leg (+), through a 1K resistor | **D6** |
| Yellow LED | short leg (-) | **GND** |
| Green LED | long leg (+), through a 1K resistor | **D5** |
| Green LED | short leg (-) | **GND** |
| Ultrasonic Sensor | VCC | **VIN (5V)** |
| Ultrasonic Sensor | TRIG | **D0** |
| Ultrasonic Sensor | GND | **GND** |
| Ultrasonic Sensor | ECHO | Voltage Divider IN |
| Voltage Divider | IN | Ultrasonic Sensor ECHO |
| Voltage Divider | OUT | **D2** |
| Voltage Divider | GND | **GND** |

Join all **GND** wires on the blue (-) line of the breadboard.

**Voltage divider:** this sensor can send 5V, but the ESP8266 pin accepts only 3.3V. Three 1K resistors make it safe. Do not skip them.

> On some NodeMCU boards VIN does not give 5V from USB. Then use the pin named **VU**.

## Parts

- ESP8266 NodeMCU
- Red LED
- Yellow LED
- Green LED
- HC-SR04 ultrasonic sensor
- 6 x 1K resistor
- Breadboard and jumper wires
- A box about 20 cm deep

## Steps

1. Unplug the USB cable. Connect the wires as in the picture.
2. Ask a mentor to check the wiring, then plug in the USB cable.
3. Open `Smart_Dustbin.ino` in Arduino IDE.
4. Choose **Tools > Board > NodeMCU 1.0 (ESP-12E Module)** and your **Port**.
5. Press **Upload**.
6. Open the Serial Monitor and choose **115200** baud.
7. On your phone, turn mobile data off and join the WiFi **BCC-Smart-Dustbin** (password `bcc12345`).
8. Open **http://192.168.4.1** in the phone browser. If the phone says "no internet", stay connected.

## What you will see

Put the sensor on top of the box, looking down. Add crumpled paper: the percentage goes up. No box? Move a book toward the sensor.

## How the code works

- The board makes its own WiFi, so no internet is needed.
- `showPage()` builds the web page as text and sends it to the phone.
- The page loads again every 2 seconds, so the values stay fresh.
- Less distance means it is more full. `constrain()` keeps the percentage between 0 and 100.

## Try it yourself

1. Measure your own box and change `EMPTY_CM`.
2. Add a buzzer that beeps when the dustbin is full.

## Not working?

- **Distance is always 0:** check TRIG, ECHO, 5V and GND.
- **Strange numbers:** put the sensor in the middle, away from the walls of the box.
