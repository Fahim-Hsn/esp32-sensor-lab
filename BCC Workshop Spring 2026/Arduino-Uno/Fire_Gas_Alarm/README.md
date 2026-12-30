# Fire and Gas Alarm

A kitchen alarm. Fire gives one long sound, gas gives short beeps.

**Board:** Arduino Uno

## Wiring

![Fire and Gas Alarm wiring diagram for Arduino Uno](./wiring.svg)

| Part | Pin on the part | Connect to |
| :--- | :--- | :--- |
| Flame Sensor | VCC | **5V** |
| Flame Sensor | DO | **2** |
| Flame Sensor | GND | **GND** |
| Gas Sensor | VCC | **5V** |
| Gas Sensor | AO | **A0** |
| Gas Sensor | GND | **GND** |
| Green LED | long leg (+), through a 1K resistor | **5** |
| Green LED | short leg (-) | **GND** |
| Red LED | long leg (+), through a 1K resistor | **7** |
| Red LED | short leg (-) | **GND** |
| Buzzer | long leg (+) | **8** |
| Buzzer | short leg (-) | **GND** |

Join all **GND** wires on the blue (-) line of the breadboard. Join all **5V** wires on the red (+) line.

> The pin order can be different on your sensor. Always read the names printed on it.

## Parts

- Arduino Uno
- Flame sensor
- MQ gas sensor
- Green LED
- Red LED
- Active buzzer (TMB12A05)
- 2 x 1K resistor
- Breadboard and jumper wires

## Steps

1. Unplug the USB cable. Connect the wires as in the picture.
2. Ask a mentor to check the wiring, then plug in the USB cable.
3. Open `Fire_Gas_Alarm.ino` in Arduino IDE.
4. Choose **Tools > Board > Arduino Uno** and your **Port**.
5. Press **Upload**.
6. Open the Serial Monitor and choose **9600** baud.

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

1. Change 120 to make the gas alarm more or less sensitive.
2. Make the red LED blink during an alarm.

## Not working?

- **Gas alarm never stops:** press the reset button in clean air.
- **Says FIRE without fire:** keep it away from sunlight, or turn the small screw on the flame sensor.
