# FogSonar: ultrasonic fog alert for vehicles

**Team EchoVision** · Road Safety Hackathon

A low-cost air sonar that warns riders of obstacles in dense fog, using ultrasonic echoes the way bats do.

---

## 1. Theme and problem

**Theme:** Protecting two-wheeler riders and pedestrians

 in 2024, two-wheeler occupants (46.2%) and pedestrians (20.6%) together made up more than two-thirds of road deaths, and people aged 18–45 accounted for 66.1% of deaths. This theme covers rider safety gear, vehicle technology, safe crossings, being seen by other road users and behaviour change among the highest-risk groups.

**Problem.** Dense winter fog across North India cuts visibility to a few metres. A two-wheeler rider cannot see a stopped vehicle, a pedestrian crossing or an animal ahead in time to brake, and pedestrians on the road cannot be seen either. Most two-wheelers have no obstacle-detection system at all. Fog scatters light, so eyes, cameras and even LiDAR fail exactly when they are needed.

**Where FogSonar fits the theme**

| Theme area | How FogSonar addresses it |
| --- | --- |
| Vehicle technology | A low-cost add-on sensor kit made for two-wheelers, not only cars |
| Two-wheeler riders | Warns the rider in time to stop, based on their own closing speed |
| Pedestrians and safe crossing | Detects a person ahead in fog, even when they cannot be seen |
| Being seen by other road users | Sound does the "seeing" when light fails; the warning works without visibility |
| Highest-risk group (18–45) | Built for daily and delivery riders, at about ₹800 per kit at scale |

---

## 2. Solution overview

FogSonar sends short ultrasonic pings forward, listens for the echo, and turns it into three things: how far the obstacle is, how fast the gap is closing, and how much distance the rider needs to stop. It warns with lights, a buzzer and a live phone screen.

Sound passes through fog because its wavelength (8.5 mm at 40 kHz) is about 850 times larger than a fog droplet (about 0.01 mm), so it is not scattered the way light is.

**Who uses it:** two-wheeler riders first (daily commuters and delivery riders), then autos, tractors and older trucks in fog-prone regions, fitted as a low-cost add-on kit.

| Warning | Light | Buzzer | When |
| --- | --- | --- | --- |
| Clear | Green | Off | Nothing close, nothing approaching fast |
| Caution | Blue | Slow beep | Closer than 1.5 × stopping distance, or under 150 cm |
| Danger | Red | Constant | Closer than the stopping distance, or under 80 cm |

---

## 3. How it works

### Measurement (every 0.1 s)

1. **Distance.** The sensor times its own echo: distance = speed of sound × time ÷ 2. The speed of sound is corrected for air temperature (331.3 + 0.606 × T m/s).
2. **Relative speed.** The change in distance between readings gives how fast the gap is shrinking. The sensor rides on the vehicle, so this already combines the vehicle's speed and the object's speed.
3. **Stopping distance.** speed × (1.5 s reaction + 0.4 s system delay) + speed² ÷ (2 × 5 m/s² wet-road braking).
4. **Decision.** Gap below the stopping distance gives red; below 1.5 × gives blue; otherwise green.

Example: an object closing at 1 m/s needs 1 × 1.9 + 1² ÷ 10 = 2.0 m to stop, so red starts at 2.0 m and blue at 3.0 m. A far object closing fast turns red early; a near object that is not moving stays blue.

| Case | Relative speed seen | Stopping-distance accuracy |
| --- | --- | --- |
| Obstacle stopped | Our speed | Exact |
| Slower vehicle ahead | Our speed − its speed | Exact |
| Oncoming vehicle | Our speed + its speed | Warns slightly early (safe side) |

### False-alarm filters

- An object must appear in 3 readings in a row (0.3 s) before any warning, so a flying plastic bag is ignored.
- Each reading is the middle of 3 quick pings; a jump of more than 1.5 m between readings resets the speed.

### Rhythm pattern (amplifier mode)

Each unit sends a pattern (tick, 2 ms gap, tick) and accepts only echoes that come back with the same gap, like a bat recognising its own call. Pings from other vehicles have a different rhythm and are ignored. With 0.2 ms ticks and 100 ms cycles, the chance that another vehicle's tick lands on our echo is about 0.4% per vehicle per reading (1.6% worst case with 2-tick pings).

### Architecture

![Wiring map](docs/wiring_map.svg)

| Block | Parts | Job |
| --- | --- | --- |
| Controller | ESP32 | Timing, maths, warnings, Wi-Fi phone page |
| Basic sensor | HC-SR04 | Distance sensing; covers objects under 60 cm in amplifier mode |
| Transmitter | IRLZ44N MOSFET at 12 V + T transducer | Sends the rhythm pattern at 40 kHz |
| Receiver | R transducer + LM358 two-stage amplifier + diode detector | Amplifies weak echoes and reads echo strength |
| Outputs | 3 LEDs, buzzer, phone page | Warn the rider |

Full pin map and circuits: [docs/wiring.md](docs/wiring.md). Board layouts: [main board](docs/main_board_2d.png), [amplifier board](docs/amp_board_2d.png), [connection map](docs/connection_map.png). Build photos: [photos/](photos/).

---

## 4. Setup and run

### Build the hardware

Follow [docs/wiring.md](docs/wiring.md). Power rules:

- Top power strip: 5 V from the ESP32 (VIN) and ground.
- Bottom power strip: 12 V adapter, for the transmitter only. Never connect 12 V to the top strip or the ESP32.
- Join the top and bottom ground lines with one wire.

### Load the firmware

1. Install Arduino IDE 2.
2. Settings → Additional boards manager URLs: `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. Boards manager → install "esp32 by Espressif Systems".
4. Board: ESP32 Dev Module. Choose the USB serial port.
5. Tools → Upload Speed → 115200.
6. Open `FogSonar/FogSonar.ino` and upload. If it stops at "Connecting...", hold the BOOT button until writing starts.

`useAmp = true` uses the transmitter and amplifier. Set it to `false` to run with the HC-SR04 alone.

### Use it

- Serial monitor (115200): distance, speed, stopping distance, status, time to hit, echo strength.
- Phone: join Wi-Fi `FogSonar` (password `fog12345`) and open `http://192.168.4.1`. The page shows the same values and changes colour with the warning level.
- Settings at the top of the code: `temp`, `reaction`, `sysDelay`, `brake`, `redMin`, `blueMin`, `ampThresh`, `hardThresh`.

---

## 5. Components and cost

### Prototype parts

| Part | Qty | Purpose |
| --- | --- | --- |
| ESP32 DevKit (30 pin) | 1 | Controller and Wi-Fi |
| HC-SR04 ultrasonic sensor | 1 | Basic distance sensor |
| 40 kHz ultrasonic transducer pair (T + R) | 1 | Own transmitter and receiver |
| LEDs (green, blue, red) + 220 Ω | 3 each | Warning lights |
| Active buzzer, 5 V | 1 | Warning sound |
| 10 kΩ resistors | 3 | Echo divider, 5 V to 3.3 V |
| IRLZ44N MOSFET, 1 kΩ, 47 kΩ/100 kΩ | 1 each | Transmitter |
| LM358 op-amp | 1 | Receiver amplifier |
| Resistors (1 kΩ, 100 kΩ), capacitors (10 nF, 100 nF, 10 µF), 1N4148 diodes | assorted | Amplifier and detector |
| 12 V adapter + DC jack | 1 | Transmitter power |
| Breadboards + jumper wires | 2 + set | Assembly |

Prototype cost: ₹1,780

### Product cost estimate (per unit)

| | Prototype quantity | Bulk (500+ units) |
| --- | --- | --- |
| Bill of materials (estimate) | ₹1,920 – ₹3,300 | ₹610 – ₹710 |
| Landed cost with assembly and packing (estimate) | n/a | ₹750 – ₹850 |

---

## 6. Results

| Test | Conditions | Result |
| --- | --- | --- |
| Basic alarm (HC-SR04) | Indoors, hand and flat objects | Working: distance, three warning levels, buzzer, phone page |
| Relative speed and stopping distance | Person walking towards the sensor, values read on the phone page over Wi-Fi | Working: closing speed and stopping distance shown live and update as the person approaches |
| Person as target | Person walking towards the sensor | Detected: distance and warning levels change as the person comes closer |
| Range | Flat wall, measured with tape | Up to about 4 m |
| Fog test (HC-SR04) | Steam from a steamer between sensor and target | Target still detected through the steam |

### Boosted receiver (T + R + LM358): build and debug log

The boosted mode (our own 40 kHz transmitter T driven at 12 V, and receiver R with a two-stage LM358 amplifier) is built on a second breadboard. It is **not working yet**. These are the tests we ran, in order, and what each one showed. The test sketches are in [tests/](tests/).

| # | Test | What we saw | What it told us |
| --- | --- | --- | --- |
| 1 | Wiring check against the circuit | Missing ground on the new board, D34 wire in the VN pin, both mid-voltage resistors going to ground, one diode reversed, a loose ground bridge between the two ground rails | Fixed all five |
| 2 | Full test (`FullTest`): lights, buzzer, HC-SR04, amplifier with T silent | Lights, buzzer and HC-SR04 fine. Amplifier output 626 to 677 (out of 4095) with T switched off | The amplifier was making its own signal (self-oscillation) |
| 3 | Bypassed stage 2 (one stage only) | Output dropped to 0 with T off | Stage 2 (gain about 100) was the part oscillating |
| 4 | T check with the HC-SR04 (`TRCheck`): T on for 3 s, off for 3 s | With nothing in front, the HC-SR04 said "no echo" while T was off, and read a false 44 to 57 cm while T was on | T is sending 40 kHz sound |
| 5 | Ping length test (`PingLengthTest`): 0.2, 1, 3, 10, 50 ms pings | Long pings gave readings, short ones mostly 0, numbers jumping between 0 and about 500 | Something reached the amplifier, but not steadily |
| 6 | Stage 2 back at low gain: three 100k in parallel (about 3x), then three 47k (about 6x) | Output stayed at 0 with T off in both cases, no oscillation | Low gain keeps stage 2 stable |
| 7 | Same test with R pulled out of the board | Readings still appeared while T was on | What the amplifier picked up was electrical noise from T's 12 V switching, not sound through R |

**Where it stands:** the amplifier is now stable on its own, and T is confirmed to transmit. What R receives is still hidden under electrical pickup from the transmitter's 12 V switching, which leaks through the breadboard and wiring into the amplifier input. Next steps: twist T's two wires together, move T away from R and the LM358, and give the amplifier its own ground wire back to the ESP32. Then repeat test 7 (R out should read 0) before measuring echoes. We had no oscilloscope, so every step was read through the ESP32's ADC on the serial monitor.

### Where it fails or is limited

- The prototype reaches up to about 4 m (measured). The 15 m target is for the final product (25 kHz sealed transducers, 100 V driver, horn).
-• Prototype reaches ~4 m (measured) vs. 15 m final product target: The full 15 m design uses 25 kHz sealed transducers, a 100 V driver, and two-stage echo amplification. In bench tests, the second-stage receiver amplifier showed a high idle baseline (ADC readings ~800 in a quiet room), saturating the output and masking weak long-range echoes. Because of this, the current prototype runs without the second amplification stage—capping detection at ~4 m and reducing sensitivity to soft, sound-absorbing objects.
- With 15 m of range, a normal driver can fully stop up to about 22 km/h on a wet road, typical of dense fog. Above that the warning still lowers crash speed.
- Reaction time and braking are fixed settings; real drivers and roads vary.
- Without the amplifier the sensor cannot tell hard from soft objects, and a very absorbent soft object may not be detected.
- The sensor cannot separate the vehicle's own speed from the object's.
- In very heavy traffic with many units, more readings are lost and updates slow down.
- No horn in the prototype; it is part of the final product design.

### Prototype vs final product

| | Prototype | Final product |
| --- | --- | --- |
| Frequency | 40 kHz | 25 kHz (less absorption in humid air) |
| Transducers | 40 kHz pair | Sealed, high-power 25 kHz pair |
| Driver | IRLZ44N at 12 V | 100 V pulse transformer + MOSFET |
| Build | Breadboard | PCB, IP67 enclosure, potted |
| Horn | None | Moulded horn |
| Power | USB + 12 V adapter | Vehicle battery via buck converter with surge protection |

---

## 7. Demo and pitch links

- Demo video: https://drive.google.com/file/d/1WBBZ7zpH14FkqgmAfCcevMrcF_znILnI/view?usp=drivesdk
- Pitch deck: https://docs.google.com/presentation/d/1pS0xIR_2y2xDzNAU7A9TXDr96TM2KMP_/edit?usp=drivesdk&ouid=101862326359245142304&rtpof=true&sd=true
- idea submission: https://docs.google.com/presentation/d/1BoZ0IK2ardtY0K4JmdfBGkNbApBj3P1V/edit?usp=drivesdk&ouid=101862326359245142304&rtpof=true&sd=true
---

## 8. Team

**Team EchoVision**

| Name | Role / what they built |
| --- | --- |
| Vanshika Sejwani | Hardware build, firmware, testing and problem solving |
| Utkarsh Sahare | Pitch deck design ;research work; helped with problem solving |
| Saloni | Financials and cost estimates; software work; helped with problem solving |

---

## Repository layout

```
FogSonar/FogSonar.ino        firmware
docs/wiring.md               pin map and circuits
docs/wiring_map.svg          wiring diagram
docs/main_board_2d.png       main board layout
docs/amp_board_2d.png        amplifier board layout
docs/connection_map.png      every connection, as a checklist
photos/                      build photos
README.md                    this file
```