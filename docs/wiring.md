# Wiring

All parts sit on a breadboard. The ESP32 is wide, so only its VIN-side pin row is used.

Power rules:
- Top edge strip: red = 5 V (from ESP32 VIN), blue = ground
- Bottom edge strip: red = 12 V (adapter, transmitter only), blue = ground
- Top blue and bottom blue are joined with one wire
- 12 V must never touch the top red line or the ESP32

## ESP32 pin map

| ESP32 pin | Goes to | Purpose |
| --- | --- | --- |
| VIN | Top red line | 5 V out from USB |
| GND | Top blue line | Ground |
| D13 | HC-SR04 Trig | Start a ping |
| D33 | Echo divider (line X) | Echo signal at 3.3 V |
| D25 | 220 Ω → green LED | Clear |
| D26 | 220 Ω → blue LED | Caution |
| D27 | 220 Ω → red LED | Danger |
| D14 | Buzzer + | Beep |
| D32 | IRLZ44N gate | Transmitter (amp mode) |
| D34 | Amplifier detector output | Echo strength (amp mode) |

## HC-SR04

- VCC → top red, Gnd → top blue, Trig → D13
- Echo → voltage divider → D33:
  - R1 10 kΩ: Echo line → line X
  - R2 10 kΩ: line X → line Y
  - R3 10 kΩ: line Y → ground
  - Line X = 5 × (20 ÷ 30) = 3.33 V → D33

## LEDs and buzzer

- Each LED: long leg (+) ← 220 Ω ← ESP32 pin; short leg (−) → blue line
- Buzzer: + leg ← D14; − leg → blue line

## Transmitter (IRLZ44N)

Legs with the writing facing you, left to right: G, D, S.

- G → D32
- S → bottom blue (ground)
- 47 kΩ or 100 kΩ from G to S (keeps it off at start-up)
- 1 kΩ from D → bottom red (12 V)
- T transducer (40 kHz): one leg to the D line, other leg to the bottom red line (T sits on the amplifier board, see below)

## Amplifier board (LM358, 5 V)

The amplifier, the T and R transducers sit on a second breadboard next to the main one.

Power for the second board:
- Main board top red (5 V) → second board top red; main board top blue (ground) → second board top blue
- On the second board: top red → bottom red, top blue → bottom blue
- Never bring 12 V onto the second board

Chip across the middle groove. The leg next to the dot is pin 1; pins 1–4 run along one side, pins 5–8 come back along the other, so pin 8 sits across the groove from pin 1.

1. Pin 8 → red (5 V); pin 4 → blue (ground)
2. 100 nF (104) from pin 8 → blue
3. Middle voltage V (2.5 V): 1 kΩ red → V, 1 kΩ V → blue, 10 µF from V (+, long leg) to blue. V → pin 3 and V → pin 5
4. Stage 1: 100 kΩ pin 1 ↔ pin 2; 1 kΩ pin 2 → line IN; 10 nF (103) line IN → line R
5. R transducer (40 kHz): one leg in line R, other leg to blue (ground)
6. Stage 2: 10 nF (103) pin 1 → line IN2; 1 kΩ line IN2 → pin 6; 100 kΩ pin 6 ↔ pin 7
7. Echo detector:
   - 10 nF (103) from pin 7 → node A
   - 1N4148 D1: stripe at node A, other end to blue (ground)
   - 1N4148 D2: plain end at node A, stripe at OUT
   - 100 nF (104) OUT → blue, 1 kΩ OUT → blue
   - OUT → ESP32 D34 (on the main board)
8. T transducer (40 kHz) on the second board: one leg → IRLZ44N D line on the main board, other leg → main board bottom red (12 V)

Each LM358 stage gives up to about 25× at 40 kHz, so two stages give a few hundred times in total.