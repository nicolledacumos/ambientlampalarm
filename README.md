# ambient lamp alarm

(a/n: this readme and code is from my groupmate's repo [wesleyjams](https://github.com/wesleyjams/ambient-alarm/tree/main), but includes the information found on our google doc for one-stop viewing!)

<img width="1043" height="745" alt="Screenshot 2026-12-03 at 11 32 59 PM" src="https://github.com/user-attachments/assets/3228a175-dc14-463b-a509-79853d6f0f51" />

<img width="1010" height="711" alt="Screenshot 2026-12-03 at 11 33 58 PM" src="https://github.com/user-attachments/assets/45e26a54-be2c-4783-a4d2-41c1619d3b4e" />

For our final project, we created an interactive lamp and clock that uses conductive charcoal, proximity sensing, LED strips, and an ESP32 to drive the system. The lamp features buttons that use conductive charcoal as capacitive touch sensors, allowing users to turn the lamp on and off, adjust color and brightness, and access the respective web page, which serves as the hub for setting the alarm for the lamp.

There is a mmWave sensor inside the lamp that detects when people enter the room, prompting the LEDs to turn on. There is also a buzzer that adds audio to the alarm. The presence detection didn’t make for a very good active input, largely because it is directional and the best direction for it to face is forward. It was decided that it would be best to allow the mmWave sensor to be relatively rudimentary and focus on the capacitive buttons.

For the overall design, we decided to go for a wood-based, shoji-inspired product that features Japanese joinery and a laser cut voronoi pattern into the wood panels. Due to time constraints, we used tracing paper as our lamp backing, which provides the right amount of transparency for our LEDs. 

One of our challenges after presenting our project pitch was understanding our scope given the limited time constraints. Initially we wanted to include a mmWave sensor to have the product detect when people are nearby, but figuring out the bio materials and fabricating the lamp ended up taking a good amount of time. Because our group wanted to focus primarily on the biomaterial aspect of the project, we had to pivot our idea to ensure that the charcoal was usable by the due date. Another challenge was designing the alarm, with more time we could have been able to dial in the alarm state dynamics instead of a standard interaction. We would have continued experimenting with the mmWave sensor in real world scenarios and sleep/wake cycles. 

For the main button interactions, we wanted to explore making the buttons out of a high-capacitance, epoxy-like gelatin. To do this, we found a recipe for an epoxy-like gelatin and sampled two options for increasing its capacitance: a high-salinity recipe and an activated charcoal recipe. After the first round of testing, we found that the high-salinity recipe did not create any capacitance, while the charcoal did (though minimal). Because the samples took one week to dry, we only had one more shot at making a substance with touch capacitance, and it had to dry in the final piece. Since we had established some capacitance, we doubled the amount of ground activated charcoal, poured the new mixture into the piece, and hoped for the best. Fortunately, it was successful.

In reflection, there was a lot we could have done differently, and there were some interesting pushes and pulls between the gelatin (a natural insulator), the charcoal (conductive), and the water content (needed to keep it a pourable trace). If we had had more time, we would have workshopped this recipe further to create something more reliable and less temperamental. All told, we are happy with the result and proud of what we did in the three weeks we had.

View the demo here -> [![lamp demo](https://img.youtube.com/vi/5pL5sB6oPgE/0.jpg)](https://www.youtube.com/watch?v=5pL5sB6oPgE) 

Links to additional videos related to the additional functionality as well as the web page that allows users to set their alarm preference below (these may also be found in the link above).. 

[mmWave sensor](https://drive.google.com/file/d/1vNpfh70mEdgPOIXVI5ZHpKzn0Wo0LVgH/view?usp=sharing)

[alarm demo](https://drive.google.com/file/d/1dAo1q9YpJi4f7Dw6IyPT57BtL-GrNC7s/view?usp=drive_link)

<img width="240" height="522" alt="Screenshot 2026-12-03 at 11 42 16 PM" src="https://github.com/user-attachments/assets/b51e4769-b5d1-42d4-862d-f1b19ffaee7c" />


## About the product

A bedside lamp that wakes you with light first and sound second. It is controlled by three touch pads cast from
conductive gelatin, uses a 24 GHz radar to turn itself off when the room is empty, and serves its own web page for
setting the alarm. The alarm needs no internet, server or phone.

ESP32, PlatformIO, Arduino framework.

## Using it

| Pad | Tap | Hold | During sunrise or alarm |
| --- | --- | --- | --- |
| Brightness | Next level | Ramp up or down | Snooze |
| Colour | Next colour | Drift through colours | Snooze |
| On/Off | On or off | | Dismiss |
| All three for 3 s | | Open or close the phone page | Dismiss |

- **Alarm:** a 20-minute sunrise ends at full light at the set time. A quiet buzzer note joins 2 minutes later.
  Snooze lasts 9 minutes and works 3 times. After 45 minutes unanswered it stops and leaves the lamp on.
  Holding any pad for 5 s also dismisses it, so one failed pad can't trap you.
- **Room sensing:** after 10 minutes with nobody detected the lamp fades off, and comes back when someone returns.
  It only does this if the radar was what turned it off, and never during quiet hours (22:00-07:00 by default).
- **Phone page:** grip all three pads (blue flash), join the lamp's Wi-Fi and open `http://192.168.4.1`. Set the
  alarm time, days, sunrise length and quiet hours. Opening the page also sets the lamp's clock from the phone.
- **Turning the lamp off:** a green flash means an alarm is set for the next 24 hours. Red means the clock can't be
  trusted. No flash means no alarm.

## Hardware

| Part | Connection (ESP32 GPIO) |
| --- | --- |
| ESP32 dev kit (ESP32-D0WD-V3, 4 MB) | |
| WS2812B strip, 40 LEDs (four corners of 10) | data 18 |
| DS3231 real-time clock (ZS-042 board) | SDA 21, SCL 22 |
| HLK-LD2410 radar | ESP32 RX 26, TX 25 |
| Passive piezo buzzer | 23 |
| Gelatin touch pads: Brightness, Colour, On/Off | 14, 27, 33 |

The lamp currently runs from USB, so the firmware limits the strip to about 400 mA (200 mA while Wi-Fi is on).
At full white 40 LEDs could draw about 2.4 A.

## Building

With [PlatformIO](https://platformio.org/) installed:

```sh
pio run -t upload      # build and flash
pio device monitor     # serial console, 115200 baud
```

Set the clock from the phone page, or type `T2026-12-02T14:30:00` in the console. `H` lists the other commands,
including test alarms, a 20x demo speed and raw sensor logs.

Before using it, change the Wi-Fi password in `include/config.h` and the time zone if you are not in Denver.

## Code

| Path | Role |
| --- | --- |
| `src/main.cpp` | `setup()` and the loop, which runs each module in turn |
| `src/controller.cpp` | Makes every decision: what pads mean, alarm priority, radar rules |
| `src/alarm_logic.cpp` | Alarm timing as a function of the current time and a few saved values |
| `src/touch_buttons.cpp` | Raw pad readings to taps, holds and grips |
| `src/room.cpp` | Radar detections to a slow "occupied" or "empty" |
| `src/lights.cpp`, `src/buzzer.cpp` | Output only |
| `src/clock_rtc.cpp`, `src/settings.cpp` | Clock (stored as UTC) and settings in flash |
| `src/portal.cpp`, `src/portal_page.h` | Wi-Fi access point and web page |
| `src/console.cpp`, `src/touch_probe.cpp` | Serial commands and a touch measurement tool |
| `include/` | Pin numbers and every tunable value |

Choices that shaped it:

- The alarm's state is calculated from the clock rather than counted, so a reboot during an alarm carries on
  where it was.
- The radar only switches the lamp. It cannot affect the alarm.
- If the clock may be wrong, the lamp says so instead of guessing a time.
- The loop never blocks; all timing uses `millis()`.

## Touch sensing on gelatin pads

The pads give a small, drifting signal. Measured in the lamp, a touch lowers a pad's reading by 6.5-12 %, a hand
nearby can lower it by up to 6 %, and neighbouring pads pick up each other's touches. `touch_buttons.cpp` handles
this with:

1. a median of three samples to remove spikes;
2. a baseline per pad that follows slow drift but ignores the brief jump as a finger lands;
3. separate press and release thresholds for each pad, set from recordings;
4. a comparison between pads, so that leakage into a neighbour is ignored while a three-pad grip still counts.

## Tests

```sh
./test/host/run.sh
```

Runs on a computer (macOS, any C++17 compiler), with no board. It covers the alarm rules including snooze limits,
reboots and daylight saving; the whole control flow with simulated pads and radar; and touch behaviour under the
measured noise.

To tune the pads, record them with `test/host/touch_capture.py` and run the recording through the real touch code
with `test/host/build/replay <log>`.

## Status and limitations

- Lamp control and the alarm (ring, snooze, dismiss) have been tried on the hardware.
- The phone page's Wi-Fi opens and closes on the lamp, but the page has not yet been tried from a phone.
- Radar switching passes the simulated tests, but on the lamp the radar has not yet reported an empty room.
- The clock has not been shown to keep time while unplugged. Don't rely on this as your only alarm.
- The Colour pad can change colour when a hand is only near it, and the gelatin loses sensitivity as it dries.
