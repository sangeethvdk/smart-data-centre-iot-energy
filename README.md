# IoT-Based Smart Data Centre Power Backup and Energy Management System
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
C++ controller unit test covers source transfer, DG delay, recovery, low-battery and unavailable-DG alarm, hysteresis and remote control settings. Run:
g++ -std=c++11 tests/control_test.cpp -o control_test && ./control_test
Live compilation and broker connectivity must still be verified in Wokwi and the browser.
