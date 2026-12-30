# Gas Monitor

Shows the gas value on your phone and sounds an alarm.

**Board:** ESP8266 NodeMCU

## Wiring

![Gas Monitor wiring diagram for ESP8266 NodeMCU](./wiring.svg)

| Part | Pin on the part | Connect to |
| :--- | :--- | :--- |
| Red LED | long leg (+), through a 1K resistor | **D7** |
| Red LED | short leg (-) | **GND** |
| Green LED | long leg (+), through a 1K resistor | **D5** |
| Green LED | short leg (-) | **GND** |
| Buzzer | long leg (+) | **D1** |
| Buzzer | short leg (-) | **GND** |
| Gas Sensor | VCC | **VIN (5V)** |
| Gas Sensor | GND | **GND** |
| Gas Sensor | AO | Voltage Divider IN |
| Voltage Divider | IN | Gas Sensor AO |
| Voltage Divider | OUT | **A0** |
| Voltage Divider | GND | **GND** |

Join all **GND** wires on the blue (-) line of the breadboard.

**Voltage divider:** this sensor can send 5V, but the ESP8266 pin accepts only 3.3V. Three 1K resistors make it safe. Do not skip them.

> On some NodeMCU boards VIN does not give 5V from USB. Then use the pin named **VU**.

> The pin order can be different on your sensor. Always read the names printed on it.

## Parts

- ESP8266 NodeMCU
- Red LED
- Green LED
- Active buzzer (TMB12A05)
- MQ gas sensor
- 5 x 1K resistor
- Breadboard and jumper wires

## Steps

1. Unplug the USB cable. Connect the wires as in the picture.
2. Ask a mentor to check the wiring, then plug in the USB cable.
3. Open `Gas_Monitor.ino` in Arduino IDE.
4. Choose **Tools > Board > NodeMCU 1.0 (ESP-12E Module)** and your **Port**.
5. Press **Upload**.
6. Open the Serial Monitor and choose **115200** baud.
7. On your phone, turn mobile data off and join the WiFi **BCC-Gas-Monitor** (password `bcc12345`).
8. Open **http://192.168.4.1** in the phone browser. If the phone says "no internet", stay connected.

## What you will see

After 20 seconds the green LED turns on. Hold a tissue with a little hand sanitizer near the sensor. The phone shows "GAS LEAK!", the red LED turns on and the buzzer sounds.

> [!WARNING]
> Never use lighter gas to test the gas sensor.

## How the code works

- The board makes its own WiFi, so no internet is needed.
- `showPage()` builds the web page as text and sends it to the phone.
- The page loads again every 2 seconds, so the values stay fresh.

## Try it yourself

1. Change the title and colors of the page.
2. Show the highest gas value so far.

## Not working?

- **Always 0:** use the AO pin, not DO.
- **Alarm never stops:** press the reset button in clean air.
