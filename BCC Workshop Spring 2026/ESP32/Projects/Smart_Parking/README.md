# Smart Parking

Three parking slots. The OLED and your phone show how many are free.

**Board:** ESP32

## Wiring

![Smart Parking wiring diagram for ESP32](./wiring.svg)

| Part | Pin on the part | Connect to |
| :--- | :--- | :--- |
| OLED Display | VCC | **3V3** |
| OLED Display | SDA | **D21** |
| OLED Display | SCL | **D22** |
| OLED Display | GND | **GND** |
| IR Sensor (Slot 3) | VCC | **3V3** |
| IR Sensor (Slot 3) | OUT | **D35** |
| IR Sensor (Slot 3) | GND | **GND** |
| IR Sensor (Slot 1) | VCC | **3V3** |
| IR Sensor (Slot 1) | OUT | **D32** |
| IR Sensor (Slot 1) | GND | **GND** |
| IR Sensor (Slot 2) | VCC | **3V3** |
| IR Sensor (Slot 2) | OUT | **D33** |
| IR Sensor (Slot 2) | GND | **GND** |
| LED (Slot 1) | long leg (+), through a 1K resistor | **D25** |
| LED (Slot 1) | short leg (-) | **GND** |
| LED (Slot 2) | long leg (+), through a 1K resistor | **D26** |
| LED (Slot 2) | short leg (-) | **GND** |
| LED (Slot 3) | long leg (+), through a 1K resistor | **D27** |
| LED (Slot 3) | short leg (-) | **GND** |

Join all **GND** wires on the blue (-) line of the breadboard. Join all **3V3** wires on the red (+) line.

> The board says **D32**, the code says **32**. It is the same pin.

> The pin order can be different on your sensor. Always read the names printed on it.

## Parts

- ESP32
- 1.3 inch OLED display
- 3 x IR sensor
- 3 x Red LED
- 3 x 1K resistor
- Breadboard and jumper wires

## Steps

1. Install the **U8g2** library: **Tools > Manage Libraries**, search `U8g2`.
2. Unplug the USB cable. Connect the wires as in the picture.
3. Ask a mentor to check the wiring, then plug in the USB cable.
4. Open `Smart_Parking.ino` in Arduino IDE.
5. Choose **Tools > Board > ESP32 Dev Module** and your **Port**.
6. Press **Upload**. If it stops at "Connecting...", hold the BOOT button.
7. Open the Serial Monitor and choose **115200** baud.
8. On your phone, turn mobile data off and join the WiFi **BCC-Smart-Parking** (password `bcc12345`).
9. Open **http://192.168.4.1** in the phone browser. If the phone says "no internet", stay connected.

## What you will see

Cover a sensor with your hand or a toy car. Its LED turns on and the number of free slots goes down on the OLED and the phone.

## How the code works

- The board makes its own WiFi, so no internet is needed.
- `showPage()` builds the web page as text and sends it to the phone.
- The page loads again every 2 seconds, so the values stay fresh.

## Try it yourself

1. Show on the page which slot is free.
2. Add a buzzer that beeps when the parking is full.

## Not working?

- **A slot always has a car:** slowly turn the small screw on that IR sensor.
- **OLED is blank:** check SDA and SCL. For a 0.96 inch OLED, change `SH1106` to `SSD1306` in the code.
