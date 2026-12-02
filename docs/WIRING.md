# Wiring and hardware notes

These assignments target a typical ESP8266 NodeMCU 1.0 board. Check the board labels and the exact Ra-02 carrier before wiring. `D#` labels are NodeMCU aliases, not GPIO numbers.

## Transmitter and receiver radio pins

| Signal | NodeMCU pin | ESP8266 GPIO |
|---|---|---:|
| SX1278 SCK | D5 | 14 |
| SX1278 MISO | D6 | 12 |
| SX1278 MOSI | D7 | 13 |
| SX1278 NSS/CS | D8 | 15 |
| SX1278 RESET | D0 | 16 |
| SX1278 DIO0 | Not connected | - |

The firmware polls the SX1278 IRQ registers, so it uses LoRa library polling mode (`DIO0 = -1`) and does not require DIO0 wiring. This avoids using GPIO0/GPIO2 for the radio.

## Transmitter sensors

| Device signal | NodeMCU pin | ESP8266 GPIO | Notes |
|---|---|---:|---|
| BMP280 SDA + MPU6050 SDA | D1 | 5 | Shared I2C bus |
| BMP280 SCL + MPU6050 SCL | D2 | 4 | Shared I2C bus |
| GPS TX | D4 | 2 | Connect to ESP RX only; GPS RX is unused |
| Common ground | GND | - | All modules share ground |

GPS UART is SoftwareSerial at 9600 baud. Do not connect the GPS to NodeMCU USB UART pins GPIO1/GPIO3. GPIO2 (D4) is a boot strap pin and must be HIGH at reset; a UART TX output normally idles HIGH, but confirm the GPS breakout behavior.

The mapping uses D4 and D8 boot strap pins. Avoid peripherals that force GPIO2 LOW or GPIO15 HIGH during reset. GPIO15/D8 must be LOW during reset. Ensure the SX1278 NSS input or carrier does not prevent this.

The receiver uses the same radio pins, has no GPS or I2C sensors, and sends received packets over USB Serial at 115200 baud.

## Voltage and power

- ESP8266 GPIO is 3.3 V only. Never feed 5 V logic to the Ra-02, BMP280, MPU6050, GPS UART, or ESP GPIO.
- A bare SX1278/Ra-02 is a 3.3 V device; never power its VCC from 5 V. Verify whether a breakout includes regulation or level shifting.
- Use a clean 3.3 V rail with transient capacity of at least 500 mA for the ESP8266 and radio; 700 mA or more gives useful margin. The radio supply must hold voltage during transmit bursts. Place suitable local decoupling near the radio, for example 100 nF plus 100-470 uF, subject to the actual regulator/module design.
- Do not rely on the NodeMCU 3V3 pin for an external radio plus peripherals unless the regulator current and thermal limits are checked. For battery operation, use a suitable regulator and measure rail droop during transmit bursts.
- The receiver can normally be USB powered if the board and radio are wired cleanly. Keep an antenna attached whenever transmitting.
- Connect all grounds. Keep GPS and LoRa antennas separated, and route antennas away from switching regulators and sensor wiring.

## Bus and orientation notes

BMP280 usually responds at 0x76 or 0x77; MPU6050 usually at 0x68 or 0x69. The transmitter probes both BMP280 addresses. Breakout boards may contain pull-ups; keep the I2C bus pulled only to 3.3 V. MPU6050 axes depend on board orientation. Calibrate and verify the dashboard attitude display on the assembled sensor stack.

SoftwareSerial on ESP8266 can lose bytes if code blocks for long periods. GPS parsing runs continuously between telemetry sends. For a more robust design, use a configurable GPS output rate or a board with another hardware UART.
