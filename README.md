# RFID Access-Controlled Two-Floor Elevator (Arduino)

A small Arduino project that controls a two-floor elevator model with RFID access control. The elevator only responds to the floor switches after a valid RFID card is scanned. IR sensors detect the floor position, and LEDs plus a buzzer give feedback.

## Features

- RFID card authentication using the MFRC522 reader
- Whitelist of allowed card UIDs
- Two-floor movement with IR position sensors
- Floor call switches that are blocked without a valid card
- Green LED and buzzer for access granted, red LED and buzzer for denied
- Auto-expiring access window and a motor safety timeout
- Servo outputs for door mechanisms (kept closed by default)

## Hardware

| Component | Qty |
|-----------|-----|
| Arduino Uno / Nano | 1 |
| MFRC522 RFID reader + cards/tags | 1 |
| IR obstacle sensors (floor detection) | 2 |
| Push buttons / switches | 2 |
| Servo motors (SG90 or similar) | 2 |
| DC motor + motor driver (e.g. L298N) | 1 |
| Green LED, Red LED + resistors | 1 each |
| Buzzer | 1 |

## Pin Mapping

| Function | Arduino Pin |
|----------|-------------|
| RFID RST | 9 |
| RFID SDA (SS) | 7 |
| RFID SCK / MOSI / MISO | 13 / 11 / 12 |
| Buzzer | 2 |
| Green LED | 3 |
| Red LED | 4 |
| Servo 1 / Servo 2 | 5 / 6 |
| IR1 (floor 1) | 8 |
| IR2 (floor 2) | A2 |
| Switch 1 / Switch 2 | A3 / A4 |
| Motor IN1 / IN2 | A0 / A1 |
| Motor enable | A5 |

> **Note:** IR2 is on `A2` instead of pin 10. Pin 10 is the hardware SPI SS pin and can disturb the RFID reader if used as an input.

## Libraries

Install from the Arduino Library Manager:

- `MFRC522` by GithubCommunity
- `Servo` (built in)
- `SPI` (built in)

## Setup

1. Wire the components according to the table above.
2. Open the sketch in the Arduino IDE and upload it.
3. Open the Serial Monitor at **9600 baud**.
4. Scan your card and copy the printed UID, for example `Card UID: 10 6B 0F 1B`.
5. Paste it into the whitelist in the code:

   ```cpp
   const String allowedTags[] = {
     "10 6B 0F 1B"
   };
   ```
6. Re-upload the sketch.

## How It Works

1. Scan an allowed card. The green LED and buzzer confirm access.
2. For the next 10 seconds (and while the elevator is moving), the floor switches are active.
3. Press **Switch 2** to go up. The motor stops when IR2 detects the elevator at floor 2.
4. Press **Switch 1** to go down. The motor stops when IR1 detects the elevator at floor 1.
5. Without a valid card, pressing a switch only triggers the red LED and a warning beep.
6. An unknown card triggers five red flashes with the buzzer.

## Configuration

| Constant | Description | Default |
|----------|-------------|---------|
| `SPEED` | Motor enable level | 150 |
| `ACCESS_WINDOW` | Idle time the card stays valid | 10000 ms |
| `MOTOR_TIMEOUT` | Max continuous motor run | 15000 ms |
| `DEBUG_IR` | Print IR sensor values | false |

## Project Structure

```
.
├── rfid_elevator.ino
└── README.md
```

## Troubleshooting

- **Reader not detected:** check the 3.3V power (not 5V) and the SPI wiring.
- **Motor never stops:** check the IR sensor logic (LOW = detected) and enable `DEBUG_IR`.
- **Card not recognised:** compare the UID in the Serial Monitor with the whitelist, including the uppercase letters and spaces.

## License

MIT License. Free to use and modify.
