# Aqua Mate

An ESP32 aquarium monitor and controller with an ILI9341 touch display. It shows water temperature, pH, water clarity, water level and room air conditions, runs a heater automatically, and switches a pump from the screen. It works offline: no Wi-Fi, app or cloud account is needed.

- [Features](#features)
- [Components](#components)
- [Pin diagram](#pin-diagram)
- [Wiring by component](#wiring-by-component)
- [Build and upload](#build-and-upload)
- [First start](#first-start)
- [Using the display](#using-the-display)
- [Calibration](#calibration)
- [Heater safety](#heater-safety)
- [Configuration](#configuration)
- [Troubleshooting](#troubleshooting)
- [Project structure](#project-structure)

## Features

- Live dashboard with a status line that counts sensor faults
- Water temperature in C and F, with COLD, IDEAL and HIGH bands
- 60-minute water temperature graph
- Automatic heater control with adjustable ON and OFF temperatures
- Manual pump ON/OFF button on the dashboard
- On-screen calibration for pH, clear water and touch, kept after a restart
- One status line per second on the serial monitor

## Components

| Part | Quantity | Notes |
| :--- | :--- | :--- |
| ESP32 DevKit (ESP32-WROOM-32) | 1 | PlatformIO board `esp32dev` |
| ILI9341 320x240 SPI TFT with XPT2046 touch | 1 | Display and touch share the SPI bus |
| DS18B20 waterproof probe | 1 | Water temperature |
| DHT11 | 1 | Air temperature and humidity |
| Analog water level sensor (S, +, -) | 1 | Must be the analog type |
| Analog turbidity sensor, 5V | 1 | Water clarity |
| PH-4502C module with pH probe | 1 | Water pH |
| Relay module | 2 channels | One for the heater, one for the pump |
| Resistor 4.7k | 1 | DS18B20 pull-up |
| Resistor 10k | 3 | Voltage dividers |
| Resistor 20k | 1 | pH voltage divider |
| Heater and pump | 1 each | Must be within the relay's rating |

## Pin diagram

```text
                                 ESP32 DevKit
                             +------------------+
  TFT CS       <------------ | GPIO5     GPIO27 | <------------ DS18B20 DATA  (4.7k to 3V3)
  TFT DC       <------------ | GPIO2      GPIO4 | <------------ DHT11 DATA
  TFT RESET    <------------ | GPIO16    GPIO32 | <------------ Water level S
  TFT SDI  + T_DIN  <------- | GPIO23    GPIO35 | <-[divider]-- Turbidity OUT
  TFT SCK  + T_CLK  <------- | GPIO18    GPIO34 | <-[divider]-- PH-4502C Po
  TFT SDO  + T_DO   -------> | GPIO19           |
  TOUCH T_CS   <------------ | GPIO13    GPIO26 | ------------> Heater relay IN
                             |           GPIO25 | ------------> Pump relay IN
                             |                  |
  3.3V modules <------------ | 3V3     5V / VIN | ------------> 5V modules
  Common GND   ------------- | GND          GND | ------------- Common GND
                             +------------------+
```

The diagram groups pins by function. Follow the labels printed on your board, not the positions shown here.

### Voltage dividers

The turbidity and pH modules run on 5V and can output more than an ESP32 pin tolerates. **Never connect them directly.**

```text
  Turbidity OUT --[10k]--+-- GPIO35        PH-4502C Po --[10k]--+-- GPIO34
                         |                                      |
                       [10k]                                  [20k]
                         |                                      |
                        GND                                    GND
```

### DS18B20 pull-up

```text
  3V3 --[4.7k]--+
                |
  DS18B20 DATA -+-- GPIO27
```

### Relay outputs

```text
  Pump supply + / Live ---- COM [pump relay] NO ---- Pump ---- Supply - / Neutral
  Heater supply Live ------ COM [heater relay] NO -- Heater -- Neutral
```

> **Mains warning:** 110-230V can kill. Disconnect all power before touching the wiring, keep connections in a closed box away from water, and use a residual-current device (RCD/GFCI). If you are not trained for mains wiring, ask an electrician.

## Wiring by component

**Display (ILI9341)**

| Display pin | ESP32 |
| :--- | :--- |
| VCC, LED | 3V3 on most boards; check the board's label |
| GND | GND |
| CS | GPIO5 |
| RESET | GPIO16 |
| DC | GPIO2 |
| SDI (MOSI) | GPIO23 |
| SCK | GPIO18 |
| SDO (MISO) | GPIO19 |

**Touch (XPT2046)**

| Touch pin | ESP32 |
| :--- | :--- |
| T_CLK | GPIO18, shared with SCK |
| T_DIN | GPIO23, shared with SDI |
| T_DO | GPIO19, shared with SDO |
| T_CS | GPIO13 |
| T_IRQ | Not connected |

**Sensors**

| Sensor | Power | Signal | Extra parts |
| :--- | :--- | :--- | :--- |
| DS18B20 | 3V3 | DATA to GPIO27 | 4.7k from DATA to 3V3 |
| DHT11 | 3V3 | DATA to GPIO4 | None |
| Water level | **3V3, not 5V** | S to GPIO32 | None |
| Turbidity | 5V | OUT to GPIO35 | 10k / 10k divider |
| PH-4502C | 5V | Po to GPIO34 | 10k / 20k divider |

**Relays**

| Relay | IN | VCC |
| :--- | :--- | :--- |
| Heater | GPIO26 | As printed on the board, usually 5V |
| Pump | GPIO25 | As printed on the board, usually 5V |

Connect every GND together, including the GND of any separate low-voltage supply that powers the modules.

## Build and upload

The project uses [PlatformIO](https://platformio.org/). Library versions are pinned in `platformio.ini` and download automatically.

1. Install Visual Studio Code and the PlatformIO IDE extension.
2. Clone the repository:

   ```bash
   git clone https://github.com/Fahim-Hsn/esp32-sensor-lab.git
   ```

3. Open the `aqua_mate` folder itself in VS Code, not the repository root.
4. Connect the ESP32 by USB and click **Upload**, or run:

   ```bash
   pio run -t upload
   pio device monitor
   ```

The serial monitor runs at 115200 baud. No library files need editing: the display setup is in `platformio.ini` and the LVGL setup is in `include/lv_conf.h`.

## First start

1. Leave the heater and pump disconnected from mains power.
2. On the first start, tap the arrow in each corner to calibrate the touch screen.
3. Check that the dashboard shows a value for every sensor.
4. Tap **PUMP** and check that the relay is on when the card says ON. If it is reversed, see [Configuration](#configuration).
5. Check the heater relay the same way against the **HEATER** card.
6. Calibrate the sensors, then connect the heater and pump with the power off.

## Using the display

| Item | Shows | When tapped |
| :--- | :--- | :--- |
| WATER | Water temperature and band | Color key |
| pH | pH value and calibration state | Probe voltage and details |
| CLARITY | Percentage and CLEAR, CLOUDY or DIRTY | Sensor voltage and limits |
| AIR | Air temperature and humidity | Values in C and F |
| LEVEL | Percentage and OK or LOW | Live sensor voltage |
| HEATER | ON or OFF, with the reason | Mode, reason and set temperatures |
| PUMP | ON or OFF | **Switches the pump immediately** |
| TREND | - | 60-minute temperature graph |
| Gear icon | - | Heater settings, calibration, defaults |

The pump is fully manual. It does not stop when the water level is low, and it is always OFF after a restart.

## Calibration

### pH

You need pH 7.00 and pH 4.00 buffer solutions.

1. Open **Settings** and choose **pH 7**.
2. Rinse the probe, place it in the pH 7.00 buffer and stir gently.
3. Wait for **STEADY**, about one minute, then tap **SAVE THIS READING**.
4. Repeat with **pH 4** and the pH 4.00 buffer.

The card shows **NOT CAL** until both points are saved. Until then, treat the pH value as a rough estimate.

### Clear water

Place the turbidity sensor in clean water, away from bubbles and direct light. Open **Settings**, choose **CLEAR WATER**, wait for **STEADY** and save.

### Water level

The level sensor is calibrated in the code. The default voltages are estimates, so set your own:

1. Tap **LEVEL** with the sensor dry and note the voltage.
2. Put the sensor in water up to your full mark and note the voltage again.
3. Enter both values in `include/config.h` and upload:

   ```cpp
   constexpr float LEVEL_EMPTY_V = 0.15f;  // dry
   constexpr float LEVEL_FULL_V  = 1.80f;  // full mark
   ```

Keep the electronics at the top of the sensor above the water. Resistive sensors slowly corrode, so recheck the values from time to time.

### Touch

Use **Settings > TOUCH CAL**, or hold a finger on the screen while the ESP32 starts.

## Heater safety

In AUTO mode the heater turns on below 20.0 C and off at 22.0 C by default. Both can be changed in **Settings**; choose values that suit your fish.

The firmware turns the heater relay off when:

- the water reaches 34 C, whatever the settings are
- the water temperature sensor fails
- there has been no valid reading for 5 seconds
- the sensor task hangs: a watchdog restarts the ESP32 and the relay starts OFF

The heater also stays off for at least 10 seconds between cycles.

> Software cannot protect against a relay that sticks closed. Use a heater with its own thermostat or thermal cut-off as a backup.

## Configuration

Most options are in `include/config.h`. Display and touch pins are in `platformio.ini`.

| Setting | Default | Purpose |
| :--- | :--- | :--- |
| `RELAY_ACTIVE_LOW` | `true` | Set to `false` if the heater relay works in reverse |
| `PUMP_RELAY_ACTIVE_LOW` | `true` | Set to `false` if the pump relay works in reverse |
| `LEVEL_EMPTY_V`, `LEVEL_FULL_V` | `0.15`, `1.80` | Water level calibration |
| `LEVEL_LOW_BELOW_PCT` | `30` | Level shown as LOW below this percentage |
| `HEATER_HARD_LIMIT_C` | `34` | Heater always off at this temperature |
| `TEMP_COLD_BELOW_C`, `TEMP_HIGH_ABOVE_C` | `20`, `32` | Temperature color bands |

## Troubleshooting

| Problem | What to check |
| :--- | :--- |
| Pump button does nothing | The pump relay IN must be on GPIO25. GPIO26 is the heater. |
| Relay works in reverse | Change the matching `ACTIVE_LOW` setting. |
| Relay never turns off | Some 5V relay boards do not read 3.3V as OFF. Use a 3.3V-compatible board or a level shifter. |
| Water sensor not found | DATA on GPIO27 and the 4.7k pull-up to 3V3. |
| AIR shows DHT ERROR | DHT11 power and DATA on GPIO4. |
| CLARITY shows NO SIGNAL | The sensor's 5V supply, the divider and GPIO35. |
| pH shows PROBE ERR | Probe, BNC cable, module power and GPIO34, then recalibrate. |
| LEVEL is wrong or jumps | The wire on GPIO32. An unplugged level sensor cannot be detected. |
| Touch hits the wrong place | Run the touch calibration again. |
| Display is blank or corrupted | SPI wiring and the LED pin. Keep the wires short. |

## Project structure

```text
aqua_mate/
|-- platformio.ini      Board, libraries, display and touch pins
|-- include/
|   |-- config.h        Sensor and relay pins, limits, colors, layout
|   `-- lv_conf.h       LVGL configuration
`-- src/
    |-- main.cpp        Startup and UI loop
    |-- sensors.*       Sensor reading, filtering, serial report
    |-- heater.*        Heater control and safety checks
    |-- pump.*          Manual pump relay
    |-- settings.*      Saved settings and calibration
    |-- display.*       TFT and touch drivers
    `-- ui.*            Screens
```

Sensors and heater control run on core 0, separate from the display on core 1, so drawing the screen does not delay heater decisions.
