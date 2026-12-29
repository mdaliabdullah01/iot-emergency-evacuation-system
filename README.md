# IoT-Based Emergency Alert and Intelligent Evacuation System

An embedded C++ prototype that monitors four building zones, raises an alarm when a zone overheats or a sensor fails, and directs people to a safe fire exit. It runs on an STM32 Nucleo-F401RE with Mbed OS and sends a live status dashboard to a phone over Bluetooth.

![3D model of the building with four zones and two fire exits](docs/images/model-render.jpg)

*3D model render. The enclosure is my own Creo design; the electronics are shown at typical sizes, and the wiring, STM32 board and Bluetooth module are left out.*

![Top view of the 3D model](docs/images/model-render-top.jpg)

*3D model render, top view, all zones safe.*

## Features

- Reads temperature and humidity in four zones with DHT11 sensors
- Shows each zone as safe (green LED) or in danger or faulty (red LED)
- Marks each fire exit as safe or blocked, depending on which zones are in danger
- Sounds buzzers at both exits during an emergency or a sensor fault
- Detects failed reads and out-of-range values
- Sends readings, exit status and evacuation instructions to a phone through an HM-10 module

## How the routing works

The building has Zones A and B on the left, C and D on the right, and a corridor between them with an exit at each end. Zones A and C are next to the upper exit; B and D are next to the lower exit.

| Zones in danger | Upper exit | Lower exit | Guidance |
|---|---|---|---|
| None | Safe | Safe | All clear |
| Any single zone | Safe | Safe | Nearest exit, or the other exit through the connecting zone |
| A and B | Safe | Safe | A uses the upper exit, B the lower |
| C and D | Safe | Safe | C uses the upper exit, D the lower |
| A and D, or B and C | Safe | Safe | Either exit |
| A and C, with or without one more zone | **Blocked** | Safe | Lower exit |
| B and D, with or without one more zone | Safe | **Blocked** | Upper exit |

The system updates its readings, LEDs, buzzers and dashboard in a loop, with a 2-second wait between cycles.

## Test results

The tests used a lowered threshold of 27 °C so that an emergency could be triggered safely.

The left column has screenshots of the live dashboard that the prototype sent to a phone over Bluetooth during each test. The right column shows the matching LED states on the 3D model.

| Test and recorded readings | LED states (3D model render) |
|---|---|
| **Normal**<br>A 26 °C, B 26 °C, C 26 °C, D 26 °C<br>Status: ALL CLEAR<br><br><img src="docs/images/dashboard-normal.jpg" alt="Phone dashboard: all zones safe, status ALL CLEAR" width="300"> | <img src="docs/images/test-normal.jpg" alt="All zones and both exits green" width="460"> |
| **Fire in Zone A**<br>A 29 °C, B 26 °C, C 26 °C, D 26 °C<br>Both exits stay open<br><br><img src="docs/images/dashboard-zone-a.jpg" alt="Phone dashboard: Zone A in danger at 29 C, both exits safe" width="300"> | <img src="docs/images/test-zone-a.jpg" alt="Zone A red, other zones and both exits green" width="460"> |
| **Fire in Zones A and C**<br>A 28 °C, B 26 °C, C 28 °C, D 26 °C<br>Upper exit blocked, use the lower exit<br><br><img src="docs/images/dashboard-zones-a-c.jpg" alt="Phone dashboard: Zones A and C in danger, upper exit blocked" width="300"> | <img src="docs/images/test-zones-a-c.jpg" alt="Zones A and C and the upper exit red, the rest green" width="460"> |
| **Sensor fault in Zone C**<br>Sensor unplugged<br>Status: SENSOR FAULT, both exits stay open<br><br><img src="docs/images/dashboard-sensor-fault.jpg" alt="Phone dashboard: sensor fault in Zone C" width="300"> | <img src="docs/images/test-sensor-fault.jpg" alt="Zone C red with its sensor plug removed, the rest green" width="460"> |

## Hardware

| Component | Quantity |
|---|---|
| STM32 Nucleo-F401RE | 1 |
| DHT11 temperature and humidity sensor | 4 |
| Red LED | 6 |
| Green LED | 6 |
| Active buzzer | 2 |
| HM-10 Bluetooth module | 1 |

Estimated parts cost: £45.87.

### Pin configuration

| Location | Sensor | Red LED | Green LED | Buzzer |
|---|---|---|---|---|
| Zone A | D14 (PB9) | D6 (PB10) | D7 (PA8) | – |
| Zone B | D3 (PB3) | D15 (PB8) | D9 (PC7) | – |
| Zone C | D4 (PB5) | D10 (PB6) | D11 (PA7) | – |
| Zone D | D5 (PB4) | D12 (PA6) | D13 (PA5) | – |
| Upper exit | – | A0 (PA0) | A1 (PA1) | A2 (PA4) |
| Lower exit | – | A3 (PB0) | A4 (PC1) | A5 (PC0) |

Bluetooth uses D8 (PA9) as the board's TX and D2 (PA10) as its RX, at 9600 baud. Connect the board's TX to the HM-10's RX, and the board's RX to the HM-10's TX.

### Circuit

The Proteus drawing shows an HC-05 because Proteus has no HM-10 model. The prototype uses an HM-10.

![Proteus circuit diagram](docs/images/circuit-proteus.png)

## Software design

| Class | Responsibility |
|---|---|
| `Sensor` | Reads a DHT11 and flags faults |
| `Zone` | Compares the reading with the threshold and drives the zone LEDs |
| `Alarm` | Switches both buzzers |
| `EvacuationRoute` | Decides which exits are safe and drives the exit LEDs |
| `Dashboard` | Formats the status report and evacuation instruction |
| `Bluetooth` | Sends text to the HM-10 over serial |
| `SystemController` | Owns the other objects and runs the main loop |

![UML class diagram](docs/images/uml-class-diagram.jpg)

<details>
<summary>More diagrams: system block, state and flowchart</summary>

![System block diagram](docs/images/system-block-diagram.jpg)

![State diagram](docs/images/state-diagram.jpg)

![Flowchart](docs/images/flowchart.jpg)

</details>

## Build and run

1. In [Keil Studio Cloud](https://studio.keil.arm.com), create an Mbed OS project and select the NUCLEO-F401RE as the build target.
2. Add `main.cpp` and `mbed_app.json` from this repository. The JSON file selects the standard `printf` library, which is needed to print decimal values.
3. Choose **File > Add Mbed Library to Active Project** and add a DHT library that provides `DHT.h`. It is not included here.
4. Do a clean build, then flash the board.
5. Connect to the HM-10 from a Bluetooth LE serial terminal app on your phone.

To change the alarm temperature, edit `TEMP_THRESHOLD` in `main.cpp`. It is set to 40 °C.

## Limitations and future work

- This is a teaching prototype, not a certified fire alarm.
- The DHT11 is not precise enough for real fire detection. Smoke and flame sensors would improve it.
- The routing rules cover one small layout with four zones and two exits.
- If all four zones are in danger at once, the exit LEDs and the written instruction disagree about which exit to use.
- Wi-Fi or cloud monitoring, a mobile app and battery backup are possible next steps.

## Author

**Md Abdullah Ali**, BEng Electromechanical Engineering, Coventry University

Built for the Embedded Systems Engineering module (600EN), June 2026.
