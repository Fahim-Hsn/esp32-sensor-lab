# Fire and Gas Alarm

A kitchen alarm. Fire gives one long sound, gas gives short beeps.

**Board:** ESP32

## Wiring

![Fire and Gas Alarm wiring diagram for ESP32](./wiring.svg)

| Part | Pin on the part | Connect to |
| :--- | :--- | :--- |
| Buzzer | long leg (+) | **D23** |
| Buzzer | short leg (-) | **GND** |
| Gas Sensor | VCC | **VIN (5V)** |
| Gas Sensor | GND | **GND** |
| Gas Sensor | AO | Voltage Divider IN |
| Voltage Divider | IN | Gas Sensor AO |
| Voltage Divider | OUT | **D34** |
| Voltage Divider | GND | **GND** |
| Flame Sensor | VCC | **3V3** |
| Flame Sensor | DO | **D32** |
| Flame Sensor | GND | **GND** |
| Green LED | long leg (+), through a 1K resistor | **D25** |
| Green LED | short leg (-) | **GND** |
| Red LED | long leg (+), through a 1K resistor | **D27** |
| Red LED | short leg (-) | **GND** |

Join all **GND** wires on the blue (-) line of the breadboard. Join all **3V3** wires on the red (+) line.

> The board says **D32**, the code says **32**. It is the same pin.

**Voltage divider:** this sensor can send 5V, but the ESP32 pin accepts only 3.3V. Three 1K resistors make it safe. Do not skip them.

> The pin order can be different on your sensor. Always read the names printed on it.

## Parts

- ESP32
- Active buzzer (TMB12A05)
- MQ gas sensor
- Flame sensor
- Green LED
- Red LED
- 5 x 1K resistor
- Breadboard and jumper wires

## Steps

1. Unplug the USB cable. Connect the wires as in the picture.
2. Ask a mentor to check the wiring, then plug in the USB cable.
3. Open `Fire_Gas_Alarm.ino` in Arduino IDE.
4. Choose **Tools > Board > ESP32 Dev Module** and your **Port**.
5. Press **Upload**. If it stops at "Connecting...", hold the BOOT button.
6. Open the Serial Monitor and choose **115200** baud.

## What you will see

After 20 seconds the green LED turns on. Gas gives short beeps, fire gives one long sound, and both turn on the red LED.

> [!WARNING]
> Only a mentor uses the lighter, at least 20 cm from the sensor. Keep paper and hand sanitizer away from the flame.
> 
> Never use lighter gas to test the gas sensor.

## How the code works

- First the code saves the gas value of clean air in `cleanAir`.
- Then it checks fire first, because fire is more dangerous.
- If the gas value is much higher than clean air, it is a gas leak.

## Try it yourself

1. Change 400 to make the gas alarm more or less sensitive.
2. Make the red LED blink during an alarm.

## Not working?

- **Gas alarm never stops:** press the reset button in clean air.
- **Says FIRE without fire:** keep it away from sunlight, or turn the small screw on the flame sensor.
