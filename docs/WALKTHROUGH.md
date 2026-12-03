# Wind Fan Controller: walkthrough

> **Prototype.** Compiles for ESP32, but not yet tested on real hardware. A fan that starts unexpectedly can
> injure people. Bench test with the motor disconnected first.

## 1. What it does

```
phone -> Wi-Fi -> ESP32 -> PWM-to-0-10 V module -> drive speed input -> fan motor
                    |----> isolated relay -------> drive run input (through the emergency stop)
                    ^
              physical arm switch
```

The ESP32 only gives the drive low-voltage signals. It never switches motor power.

| Control | Behaviour |
|---|---|
| Steady, Breeze, Gusty, Storm | Patterns scaled by **Strength** |
| Speed cap | Output never exceeds it |
| Soft start | Time to rise from 0 to 100 %, 3 to 30 s. Falling takes 3 s from full |
| Gust | Pushes towards the cap for 3 s, still limited by soft start |
| Ramp down | Slows to zero and stays armed |
| Record / Play loop | Captures up to 60 s of the strength slider |
| STOP | Output to zero immediately and disarms |

A short gust with a long soft start will not reach the cap. The recording is lost on power-off.

## 2. Try it without hardware

Open `web/index.html`, tick the simulated arm switch, **Take control and arm**, then choose a pattern.
To record, choose **Steady**, select **Record**, move the strength slider, then **Stop recording**.

![Narrow screen](mobile.png)

## 3. Parts

- ESP32 DevKit board
- Variable speed drive matched to the motor, and a motor and fan suited to drive operation
- **Isolated** PWM-to-0-10 V module that accepts 3.3 V PWM at 1 kHz
- **Isolated** relay module that closes on a **high** 3.3 V input (many close on low: do not use those)
- Two 10 kilohm resistors
- Maintained arm switch or key switch, and a latching emergency stop

## 4. Low-voltage wiring

| From | To |
|---|---|
| ESP32 GPIO25 | 0-10 V module PWM input |
| ESP32 GPIO26 | Relay module input |
| GPIO25 and GPIO26 | A 10 kilohm resistor from each to ground, so they stay low during boot |
| ESP32 GND | Module input grounds |
| 0-10 V module output and common | Drive analogue input and analogue common |
| Relay normally-open contact | In series with the emergency stop contact, to the drive run input |
| ESP32 GPIO27 | Arm switch, other side to GND |

Terminal names and module supply voltages differ: follow each data sheet. If the drive has a safe
torque off (STO) input, have the emergency stop wired to it.

## 5. Drive setup

Have a qualified electrician install and set up the drive.

- Speed from the 0-10 V input; start and stop from the run terminal.
- **No automatic restart** after power loss or a fault.
- Maximum frequency within the motor and fan rating.
- Its own acceleration, deceleration and current limits set for the fan.
- Motor overload protection, earth leakage protection suited to drives, and a fixed fan guard.

## 6. Load the firmware

Compile checked on 3 December 2026 with arduino-cli 1.6.0, esp32 core 4.0.0, board **ESP32 Dev Module**.

1. Install the Arduino IDE and the **esp32** boards package by Espressif, version 3 or newer.
2. In `firmware/wind_node/`, copy `secrets.example.h` to `secrets.h` and set a password.
3. Open `wind_node.ino`, choose **ESP32 Dev Module** and upload.
4. Join the `WindNode` Wi-Fi and browse to `http://192.168.4.1`.

## 7. When it stops

| Event | Result |
|---|---|
| Power-on or reboot | Disarmed, relay open |
| Arm switch opens | Disarms and stops |
| No heartbeat for 2 s, including a locked phone | Disarms and stops |
| **STOP** on any device | Disarms and stops |
| Program loop hangs | The watchdog should reboot it, **after several seconds** |

During a hang the last speed signal and relay state can persist until the reboot. The hardwired
emergency stop must not depend on the ESP32. A fan also keeps spinning while it slows down.

## 8. Bench test before use

With the motor disconnected, watching the drive display:

- [ ] Relay stays open through power-on, reset and upload
- [ ] Cannot arm with the switch open or its wire disconnected
- [ ] 100 % gives the intended maximum, and the cap limits it
- [ ] Opening the arm switch stops the drive
- [ ] Turning off the phone's Wi-Fi stops the drive within about 2 s
- [ ] Pulling the ESP32's power stops the drive
- [ ] The emergency stop works with the ESP32 still commanding full speed
- [ ] The drive does not restart by itself after its power returns

Then repeat with the motor, guard fitted, area clear and someone at the emergency stop.

## 9. Code layout

| File | Purpose |
|---|---|
| `firmware/wind_node/wind.h` | Patterns, cap, soft start, gust and recorder |
| `firmware/wind_node/link.h` | Arming, single controller, heartbeat timeout |
| `firmware/wind_node/wind_node.ino` | Pins, drive signals, Wi-Fi and web API |
| `web/index.html` | Control page and browser simulation |
| `tools/embed.py` | Rebuilds `page.h` after editing the page |
| `tests/test.cpp` | Tests for limits, ramps, presets, gust and recording |

## 10. Limitations

- No feedback from the drive: the page shows what was **commanded**, not actual fan speed.
- A slow Wi-Fi client could delay the loop.
- The Wi-Fi password is the only access control, and traffic is plain HTTP.
- Check radio use with the pyrotechnic supervisor and armourer before using Wi-Fi on set.
