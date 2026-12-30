# IoT & Embedded System Workshop: Firmware to Cloud

<p align="center">
  <img src="./assets/poster.jpg" alt="IoT and Embedded System workshop poster" width="480">
</p>

Organized by **BAIUST Computer Club**. Conducted by **Fahim Hossain**, CSE Batch 18, BAIUST.

**31 December 2026, 2:00 PM | SE Lab**

Small, hands-on projects for Arduino Uno, ESP32 and ESP8266.

---

## Find your project

**New to electronics?** Start with the Basics: [ESP32](./ESP32/#basics) | [ESP8266](./ESP8266/#basics) (LED, buzzer, IR, ultrasonic, flame, gas).

| Project | Arduino Uno | ESP32 | ESP8266 |
| :--- | :---: | :---: | :---: |
| Parking Radar | [Code](./Arduino-Uno/Parking_Radar/) | [Code](./ESP32/Projects/Parking_Radar/) | [Code](./ESP8266/Projects/Parking_Radar/) |
| Visitor Counter | [Code](./Arduino-Uno/Visitor_Counter/) | [Code](./ESP32/Projects/Visitor_Counter/) | [Code](./ESP8266/Projects/Visitor_Counter/) |
| Fire and Gas Alarm | [Code](./Arduino-Uno/Fire_Gas_Alarm/) | [Code](./ESP32/Projects/Fire_Gas_Alarm/) | [Code](./ESP8266/Projects/Fire_Gas_Alarm/) |
| Smart Traffic Light | [Code](./Arduino-Uno/Smart_Traffic_Light/) | [Code](./ESP32/Projects/Smart_Traffic_Light/) | [Code](./ESP8266/Projects/Smart_Traffic_Light/) |
| Reaction Game | [Code](./Arduino-Uno/Reaction_Game/) | [Code](./ESP32/Projects/Reaction_Game/) | [Code](./ESP8266/Projects/Reaction_Game/) |
| Gas Monitor (phone) | | [Code](./ESP32/Projects/Gas_Monitor/) | [Code](./ESP8266/Projects/Gas_Monitor/) |
| Smart Parking (phone) | | [Code](./ESP32/Projects/Smart_Parking/) | [Code](./ESP8266/Projects/Smart_Parking/) |
| Smart Dustbin (phone) | | [Code](./ESP32/Projects/Smart_Dustbin/) | [Code](./ESP8266/Projects/Smart_Dustbin/) |
| Fire Alert Node (phone) | | [Code](./ESP32/Projects/Fire_Alert_Node/) | [Code](./ESP8266/Projects/Fire_Alert_Node/) |
| Water Tank Monitor (phone) | | [Code](./ESP32/Projects/Water_Tank_Monitor/) | [Code](./ESP8266/Projects/Water_Tank_Monitor/) |

Every project folder has the code and a README with a wiring picture, steps and small challenges. For all pins, see the [Arduino Uno](./Arduino-Uno/README.md), [ESP32](./ESP32/README.md) and [ESP8266](./ESP8266/README.md) pin tables.

---

## Before you come

The board packages are large, so install them at home.

1. Install [Arduino IDE 2](https://www.arduino.cc/en/software). It includes Arduino Uno support.
2. **For ESP32 and ESP8266:** open **File > Preferences** and paste both links into *Additional boards manager URLs*, separated by a comma:
   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json,https://arduino.esp8266.com/stable/package_esp8266com_index.json
   ```
   Then open **Tools > Board > Boards Manager** and install **esp32 by Espressif Systems** or **esp8266 by ESP8266 Community**.

   For **esp32**, choose version **3.3.12** in the version list, not 4.0.0. Version 4.0.0 fails to compile on Windows when your user name contains a space (`'C:\Users\...' is not recognized`).
3. **For OLED projects:** install the **U8g2** library from **Tools > Manage Libraries**.
4. If no port appears when the board is plugged in, try another USB cable (some only charge). Then install the driver for the USB chip on your board, usually CH340 or CP2102.
5. Download this repository: **Code > Download ZIP** on the main page, then extract it.

---

## Safety rules

1. **Unplug USB before changing any wire.**
2. **ESP pins accept only 3.3V.** Use the voltage divider when your project's README shows one.
3. Never connect 5V or 3V3 directly to GND.
4. Every LED needs a 1K resistor.
5. Only a mentor uses fire. Never release lighter gas.
6. If something smells or gets hot, unplug it and call a mentor. The gas sensor being warm is normal.

---

## Plan (2.5 hours)

| Time | What we do |
| :--- | :--- |
| 2:00 - 2:15 | What are IoT and embedded systems? Uno, ESP32 and ESP8266 compared |
| 2:15 - 2:35 | Breadboard, LED and resistor, digital and analog, safety rules |
| 2:35 - 2:45 | Groups, kits, first upload (Blink) |
| 2:45 - 3:40 | Build and test the project |
| 3:40 - 4:00 | Challenges |
| 4:00 - 4:25 | Demos, 2 minutes per group |
| 4:25 - 4:30 | From local web page to cloud, and what to learn next |

---

## From firmware to cloud

```text
Sensor -> Code on the ESP (C++) -> Web page made by the ESP -> Phone browser
```

The phone projects build this whole chain without internet. In a cloud system, the ESP sends the same values to a server on the internet, so you can see them from anywhere.

---

## For mentors: running 10 projects at once

This set fits the available kit: the five Arduino Uno projects, Gas Monitor, Smart Parking and Smart Dustbin on ESP32, and Fire Alert Node and Water Tank Monitor on ESP8266. If an ESP8266 has a problem, use one of the two spare ESP32 boards with the ESP32 version.

| Item | Available | Used | Spare |
| :--- | ---: | ---: | ---: |
| Arduino Uno / ESP32 / ESP8266 | 5 / 5 / 2 | 5 / 3 / 2 | 0 / 2 / 0 |
| Ultrasonic sensor | 5 | 3 | 2 |
| IR sensor | about 10 | 9 | about 1 |
| Flame sensor | 4 | 2 | 2 |
| Gas sensor | 3 | 2 | 1 |
| 1.3 inch OLED | 2 | 2 | 0 |
| Active buzzer (TMB12A05) | 10 | 6 | 4 |
| LED (12 red, 9 green, 6 yellow) | 30+ | 27 | 3+ |
| 1K resistor | check | 30 | |

- With a 1K resistor, blue and white LEDs are very dim on ESP boards. Use red, yellow and green.
- The buzzers are **active** (TMB12A05, 5V). The code turns them on with `digitalWrite`, not `tone()`. ESP pins give only 3.3V, so they sound quieter there than on the Uno.
- If two groups build the same phone project, change `WIFI_NAME` in one of them.
