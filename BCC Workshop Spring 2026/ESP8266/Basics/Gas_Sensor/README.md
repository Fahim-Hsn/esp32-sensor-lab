# Gas Sensor

Shows how much gas is in the air as a number.

**Board:** ESP8266 NodeMCU

## Wiring

![Gas Sensor wiring diagram for ESP8266 NodeMCU](./wiring.svg)

| Part | Pin on the part | Connect to |
| :--- | :--- | :--- |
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
- MQ gas sensor
- 3 x 1K resistor
- Breadboard and jumper wires

## Steps

1. Unplug the USB cable. Connect the wires as in the picture.
2. Ask a mentor to check the wiring, then plug in the USB cable.
3. Open `Gas_Sensor.ino` in Arduino IDE.
4. Choose **Tools > Board > NodeMCU 1.0 (ESP-12E Module)** and your **Port**.
5. Press **Upload**.
6. Open the Serial Monitor and choose **115200** baud.

## What you will see

Wait 20 seconds for the sensor to heat up. Then hold a tissue with a little hand sanitizer near it. The number goes up.

> [!WARNING]
> Never use lighter gas to test the gas sensor.

## How the code works

- `digitalRead` gives only HIGH or LOW.
- `analogRead` gives a number, so we can see "a little" or "a lot" of gas.

## Try it yourself

1. Write down the number in clean air. Turn on an LED when it is 120 higher.
2. Print "GAS!" when the number is high.

## Not working?

- **The sensor is warm:** this is normal. It has a small heater inside.
- **Always 0:** use the AO pin, not DO.
