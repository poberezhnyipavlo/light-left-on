# light-left-on

ESP32 device on a bathroom shelf that notices **the light is on but nobody is there** and reminds me in Telegram.
It also sends "power is back" when the board starts after a scheduled power outage.

## How it works

| Light | Someone present | Action |
|---|---|---|
| off | — | nothing |
| on | yes | nothing |
| on | no | wait 3 min → gentle reminder → angry reminder every minute, 10 messages max |

Any change (someone enters, or the light is switched off) resets the timer and the counter.
Stepping out for a towel for 40 s does not trigger anything.

- **Light**: photoresistor module (LM393), analog output → ADC. Two thresholds with hysteresis,
  calibrated on a full day of real data (see [DESIGN.md](DESIGN.md#калібрування-датчика-світла)).
- **Presence**: HLK-LD2410C 24 GHz mmWave radar over UART. Unlike PIR, it sees a person standing
  still in the shower.
- **Telegram**: sending runs in a separate FreeRTOS task behind a length-1 queue (`xQueueOverwrite`),
  so the main loop never blocks on the network and only the latest reminder is sent.
  "Power is back" is retried until it goes through; reminders are not — the next one is the retry.

## Hardware

| Part | Connection |
|---|---|
| ESP32-WROOM-32 DevKit | USB 5 V |
| Photoresistor module (LM393), AO | GPIO 34 (ADC1 — ADC2 does not work with Wi-Fi), 3V3 |
| HLK-LD2410C radar | UART2: RX = GPIO 16, TX = GPIO 17, 256000 baud, 5 V |

## Architecture

```
src/main.cpp            adapters: ADC + radar → core → FreeRTOS queue → Telegram
lib/ReminderCore        decision: raw light + presence + time → action (no Arduino, no IO)
lib/LightStatusHandler  thresholds + hysteresis
lib/ReminderPolicy      3 min delay, repeat every minute, max 10
lib/RadarParser         streaming LD2410C frame parser
lib/Config              thresholds and timings shared by firmware and simulation
sil/                    scenario runner for the host
```

The core does not know where its inputs come from: the firmware feeds it sensors,
the simulation feeds it a text file. Both run exactly the same code.

## Build and flash

Requires [PlatformIO](https://platformio.org/).

```sh
cp include/secrets.example.h include/secrets.h   # Wi-Fi, Telegram bot token, chat id
pio run -e esp32dev -t upload
pio device monitor -e esp32dev
```

> The platform is pinned to Arduino-ESP32 **3.3.12** (pioarduino 55.03.312): core 4.0.0 crashes
> in lwIP (`pbuf_free` assert) after closing an HTTP connection. `platformio.ini` currently points
> to a local copy of the platform; see [DESIGN.md](DESIGN.md#версія-ядра-платформа).

`light_logging` is a diagnostic build that also POSTs raw light readings every 30 s to a local server —
used to calibrate the thresholds.

## Tests

```sh
pio test -e native   # unit tests: radar parser, hysteresis, reminder policy (googletest)
scripts/sil.sh       # simulation: all scenarios vs golden files
```

### Simulation (SIL)

The real decision code is compiled for the host and driven by scenario files instead of sensors,
with virtual time — an hour of a scenario runs in milliseconds. Honestly named: *scenario replay,
open loop* (the device only notifies, it does not affect its own inputs).

```
# sec   light   present
0       1400    1        # light on, I'm in the bathroom
60      1400    0        # left, light stays on
900     end
```

Output is a list of events compared with a checked-by-eye `.expected` file:

```
00:00:00 light=1400 present=1
00:00:00 on
00:01:00 light=1400 present=0
00:04:00 gentle
00:05:00 angry
...
```

Scenarios: normal shower, forgot to switch off, stepped out for a towel, walked past during escalation,
switched off from the corridor, power back at night, ignored for an hour, values near the thresholds.

## Known limitations

- No internet for longer than the whole escalation (~12 min) → no reminder arrives.
- Very sunny days may read as "light on" (accepted; hysteresis prevents flapping). Thresholds
  are tied to where the board is mounted — moving it means recalibrating.
- Simulation step is 1 s; the radar's 5 s "nobody" delay is not modelled.

Design decisions, calibration data and debugging notes (in Ukrainian): [DESIGN.md](DESIGN.md).
