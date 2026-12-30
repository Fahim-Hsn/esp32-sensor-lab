# Arduino Uno Projects

Every folder has the code and a README with a wiring picture, steps and small challenges.

In Arduino IDE select **Tools > Board > Arduino Uno**. Serial Monitor: **9600** baud.

| Project | What it does | Level |
| :--- | :--- | :--- |
| [Parking_Radar](./Parking_Radar/) | Beeps faster as an object gets closer | Easy |
| [Reaction_Game](./Reaction_Game/) | Two players, fastest hand wins | Easy |
| [Fire_Gas_Alarm](./Fire_Gas_Alarm/) | One long sound for fire, short beeps for gas | Easy |
| [Visitor_Counter](./Visitor_Counter/) | Counts people going in and out, with an OLED (needs the U8g2 library) | Medium |
| [Smart_Traffic_Light](./Smart_Traffic_Light/) | Green light when a car is waiting | Medium |

## Pins

| Part | Pin |
| :--- | :--- |
| Green / Yellow / Red LED | 5 / 6 / 7 |
| Buzzer | 8 |
| IR or flame sensor (first / second) | 2 / 3 |
| Ultrasonic TRIG / ECHO | 9 / 10 |
| Gas AO | A0 |
| OLED SDA / SCL | A4 / A5 |

**Smart_Traffic_Light** also uses 9, 10 and 11 for the LEDs of the second road.

- LED: `pin -> 1K resistor -> long leg`, `short leg -> GND`
- Buzzer (active, TMB12A05): long leg (+) to the pin, short leg to GND. Use `digitalWrite`, not `tone()`
- All sensors: VCC to **5V**, GND to **GND**
