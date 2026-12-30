# Fire Alert Node

Shows a fire alarm on your phone. The alarm stays on until you press Reset.

**Board:** ESP32

## Wiring

![Fire Alert Node wiring diagram for ESP32](./wiring.svg)

| Part | Pin on the part | Connect to |
| :--- | :--- | :--- |
| Buzzer | long leg (+) | **D23** |
| Buzzer | short leg (-) | **GND** |
| Flame Sensor | VCC | **3V3** |
| Flame Sensor | DO | **D32** |
| Flame Sensor | GND | **GND** |
| Green LED | long leg (+), through a 1K resistor | **D25** |
| Green LED | short leg (-) | **GND** |
| Red LED | long leg (+), through a 1K resistor | **D27** |
| Red LED | short leg (-) | **GND** |

Join all **GND** wires on the blue (-) line of the breadboard. Join all **3V3** wires on the red (+) line.

> The board says **D32**, the code says **32**. It is the same pin.

> The pin order can be different on your sensor. Always read the names printed on it.

## Parts

- ESP32
- Active buzzer (TMB12A05)
- Flame sensor
- Green LED
- Red LED
- 2 x 1K resistor
- Breadboard and jumper wires

## Steps

1. Unplug the USB cable. Connect the wires as in the picture.
2. Ask a mentor to check the wiring, then plug in the USB cable.
3. Open `Fire_Alert_Node.ino` in Arduino IDE.
4. Choose **Tools > Board > ESP32 Dev Module** and your **Port**.
5. Press **Upload**. If it stops at "Connecting...", hold the BOOT button.
6. Open the Serial Monitor and choose **115200** baud.
7. On your phone, turn mobile data off and join the WiFi **BCC-Fire-Alert-Node** (password `bcc12345`).
8. Open **http://192.168.4.1** in the phone browser. If the phone says "no internet", stay connected.

## What you will see

A mentor shows a small flame. The phone shows "FIRE!" and the buzzer sounds. Take the flame away and press **Reset alarm** on the phone.

> [!WARNING]
> Only a mentor uses the lighter, at least 20 cm from the sensor. Keep paper and hand sanitizer away from the flame.

## How the code works

- The board makes its own WiFi, so no internet is needed.
- `showPage()` builds the web page as text and sends it to the phone.
- The page loads again every 2 seconds, so the values stay fresh.
- `alarmOn` remembers the fire, even after the flame is gone.

## Try it yourself

1. Count the alarms and show the number on the page.
2. Make the red LED blink during an alarm.

## Not working?

- **Says FIRE without fire:** keep it away from sunlight, or turn the small screw on the sensor.
