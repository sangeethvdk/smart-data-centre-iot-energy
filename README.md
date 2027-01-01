# IoT-Based Smart Data Centre Power Backup and Energy Management System

## Project links

Wokwi: [simulation](https://wokwi.com/projects/484992067091230721)

Dashboard: [GitHub Pages](https://sangeethvdk.github.io/smart-data-centre-iot-energy/) (deployment configured; allow build time)

Repository: [source and documentation](https://github.com/sangeethvdk/smart-data-centre-iot-energy)

Educational ESP32 control and monitoring prototype. No real AC voltage, power converter, UPS battery or generator is simulated. LEDs represent source/load outputs; the C++ state machine applies exclusive source selection. Do not connect to real electrical switchgear.

## Files
- wokwi/sketch.ino, control.h, diagram.json, libraries.txt: paste as corresponding tabs in a new ESP32 Wokwi project.
- dashboard/index.html: open locally in a browser, or publish this folder as the repository root via GitHub Pages. No backend needed.
- tests/control_test.cpp: portable unit test of controller logic.

## Quick start
1. Open https://wokwi.com/projects/new/esp32 and replace sketch.ino and diagram.json with the provided content. Add new tabs called control.h and libraries.txt, copy their contents. Wokwi project uses ESP32 DevKitC V4.
2. Run the simulator. Move MAINS and DG AVAILABLE slide switches to their open positions (GPIO inputs read HIGH by pull-up; closed to ground = fail). Turn battery potentiometer to ~80%. Click the DHT22 to set temperature.
3. Open dashboard/index.html and press Connect. Broker is broker.emqx.io over TCP 1883 for the Wokwi ESP32; browser uses secure WebSockets on 8084. Both use same default topic dc-lab-86d71c9cfa12. Change the prefix in both if duplicating the project. Public broker is not secure/authenticated; use only demo data and simulation controls. The public gateway is monitored. No secrets.
4. Open the GitHub repository only if desired, upload dashboard/index.html as index.html at repo root; configure Settings > Pages > Deploy from a branch > main / root. Wokwi must remain running to receive dashboard commands. A GitHub Pages URL hosts the static dashboard, not the broker. Do not hard-code any private credentials.

## Demo
- Grid available: GRID LED, critical and auxiliary LED on; cooling based on temperature.
- Use dashboard Fail button: grid fails; UPS LED immediately shows while SOC >15%, auxiliary turns off; DG warms up for 8 s, then DG alone lights and aux resumes if requested.
- Restore: grid must be healthy for 3 s before retransfer.
- Fail DG and grid together: UPS alone; turn battery potentiometer down to 15% or less; all loads off alarm active.
- Temperature 30°C or higher starts cooling; it turns off at 27°C or lower (if not force-on). At 35°C alarm is active. A temperature-sensor fault requests cooling and alarm.
- Try remote auxiliary on/off, DG enable/disable, cooling auto/force-on. Real input switches override "restore" remote commands: a physically failed source cannot be forced available.
- SOC input is an adjustable simulation parameter, not a battery measurement. Runtime estimate = 48 V × 100 Ah × usable SOC fraction above 15% × 85% efficiency / modeled load. Loads are fixed nominal watts, not actual power measurements.
- Source and load LEDs use 220Ω resistors. No mains circuit is connected. Timing demonstrates software logic, not the transfer time of commercial UPS systems.

## Validation
A C++ controller unit test is included in tests/control_test.cpp; it was not run in this session.

## Observed simulation tests
Wokwi compiled and ran; a local browser dashboard connected to the public broker and received ESP32 telemetry. Dashboard commands were received by the ESP32. The run used a temporary serial diagnostic line; it did not change control logic and was removed afterward.

At about 80% simulated SOC and 25°C, GRID was selected, critical and auxiliary loads were on, and the dashboard showed 1.60 kW and 99 minutes of simulated backup. Grid failure selected UPS, started DG warming, kept critical on and shed auxiliary. DG subsequently became ready and was selected alone; auxiliary resumed. Grid restoration changed back to GRID after the stable delay. Timing was observed at roughly 1-second telemetry resolution, not instrumented precisely.

With grid and DG failed, UPS supplied the critical load and the generator fault alarm was active. At about 1% simulated SOC, source changed to OFF, both loads were off, alarm was active and estimated backup was zero.

At 37.7°C cooling and high-temperature alarm were on; at 29.3°C cooling remained on while the alarm cleared; at 25°C cooling switched off. Dashboard auxiliary off/on and cooling force-on/auto commands changed their respective states. After stopping the simulator, the dashboard showed stale telemetry and cleared its values.

The hosted GitHub Pages dashboard received live GRID telemetry from the saved Wokwi project. Its grid-failure command produced UPS operation and auxiliary shedding; Restore returned the simulated system to GRID.

With the DHT22 DATA wire temporarily disconnected, telemetry reported tempValid=0, alarm=1 and cooling=1; the hosted dashboard showed Sensor fault and an active alarm. The saved circuit was restored by reloading the project.

Exact threshold and timing boundaries and broker disconnection/reconnection remain unverified. These observations are simulated control logic, not real power equipment testing.

## Components and circuit
One ESP32 DevKitC V4, two slide switches, one potentiometer, one DHT22, seven LEDs and seven 220-ohm resistors. The complete editable circuit is wokwi/diagram.json.

Mains availability: GPIO32; DG availability: GPIO33. Inputs use internal pull-ups; a switch closed to ground represents failure. SOC potentiometer: wiper GPIO34, ends 3.3 V and GND. DHT22: DATA GPIO4, VCC 3.3 V, GND common.

LED outputs: GRID GPIO13, UPS GPIO14, DG GPIO25, critical GPIO26, auxiliary GPIO27, cooling GPIO18 and alarm GPIO19. Each LED is in series with a 220-ohm resistor and returns to ground. These are indicators only, not power switches.

## Control flowchart
```mermaid
flowchart TD
A[Read inputs and MQTT commands] --> B{Grid available and stable}
B -- Yes --> C[Select GRID]
B -- No --> D[Start DG if available and track 8 second warm-up]
D --> E{DG ready}
E -- Yes --> F[Select DG]
E -- No --> G{SOC above 15 percent}
G -- Yes --> H[Select UPS and shed auxiliary]
G -- No --> I[Select OFF]
C --> J[Update loads cooling and alarms]
F --> J
H --> J
I --> J
J --> K[Publish telemetry]
K --> A
```


## Labelled wiring map

```text
ESP32 DevKit V4
GPIO32 --- Mains switch --- GND
GPIO33 --- DG switch ------ GND
GPIO34 --- SOC pot wiper   (ends: 3V3 and GND)
GPIO4  --- DHT22 DATA      (VCC: 3V3; GND: GND)
GPIO13 --- GRID LED ----- 220R --- GND
GPIO14 --- UPS LED ------ 220R --- GND
GPIO25 --- DG LED ------- 220R --- GND
GPIO26 --- Critical LED - 220R --- GND
GPIO27 --- Auxiliary LED - 220R --- GND
GPIO18 --- Cooling LED -- 220R --- GND
GPIO19 --- Alarm LED ---- 220R --- GND
```
