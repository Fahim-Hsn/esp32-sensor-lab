# ESP8266 Projects

Start with **Basics**, then build a **Project**. Every folder has the code and a README with a wiring picture, steps and small challenges.

In Arduino IDE select **Tools > Board > NodeMCU 1.0 (ESP-12E Module)**. Serial Monitor: **115200** baud.

## Pins

All codes for this board use the same pins:

| Part | Pin |
| :--- | :--- |
| Green / Yellow / Red LED | D5 / D6 / D7 |
| Buzzer | D1 |
| IR or flame sensor (first / second) | D2 / D0 |
| Ultrasonic TRIG / ECHO | D0 / D2 |
| Gas AO | A0 |
| OLED SDA / SCL | D2 / D1 |

In the OLED projects (**Visitor_Counter**, **Smart_Parking**) the IR sensors use D5, D6 and D7, because the OLED needs D1 and D2.

- LED: `pin -> 1K resistor -> long leg`, `short leg -> GND`
- Buzzer (active, TMB12A05): long leg (+) to the pin, short leg to GND. Use `digitalWrite`, not `tone()`
- Ultrasonic, IR, flame and OLED modules: VCC to **3V3**. The ultrasonic sensor then needs no resistors, but never connect it to 5V on this board.

> [!WARNING]
> The gas sensor needs 5V (VIN), so its AO pin can send up to 5V. This board accepts only 3.3V. Always use this divider for gas AO:

```text
SENSOR ---[1K]---+--- ESP PIN
                 |
               [1K]
                 |
               [1K]
                 |
                GND
```

## Basics

| Code | What it does |
| :--- | :--- |
| [LED_Blink](./Basics/LED_Blink/) | Blinks an LED |
| [Buzzer_Beep](./Basics/Buzzer_Beep/) | Beeps a buzzer |
| [IR_Sensor](./Basics/IR_Sensor/) | Detects a close object and turns on an LED |
| [Ultrasonic_Distance](./Basics/Ultrasonic_Distance/) | Measures distance in cm |
| [Flame_Sensor](./Basics/Flame_Sensor/) | Detects fire |
| [Gas_Sensor](./Basics/Gas_Sensor/) | Reads the gas value |

## Projects

| Code | What it does |
| :--- | :--- |
| [Parking_Radar](./Projects/Parking_Radar/) | Beeps faster as an object gets closer |
| [Visitor_Counter](./Projects/Visitor_Counter/) | Counts people going in and out, with an OLED (needs the U8g2 library) |
| [Fire_Gas_Alarm](./Projects/Fire_Gas_Alarm/) | One long sound for fire, short beeps for gas |
| [Smart_Traffic_Light](./Projects/Smart_Traffic_Light/) | Green light when a car is waiting |
| [Reaction_Game](./Projects/Reaction_Game/) | Two players, fastest hand wins |
| [Gas_Monitor](./Projects/Gas_Monitor/) | Gas value and alarm on your phone |
| [Smart_Parking](./Projects/Smart_Parking/) | Free parking slots on OLED and phone (needs the U8g2 library) |
| [Smart_Dustbin](./Projects/Smart_Dustbin/) | How full the bin is, on your phone |
| [Fire_Alert_Node](./Projects/Fire_Alert_Node/) | Fire alarm on your phone, with a Reset button |
| [Water_Tank_Monitor](./Projects/Water_Tank_Monitor/) | Water level on your phone |
