# LoRa Rocket Telemetry (telemetry only)

An offline telemetry link for an ESP8266 NodeMCU rocket transmitter and USB-connected ground receiver. This project reports measurements only. It has no ignition, deployment, recovery-actuation, or flight-control outputs.

**Radio band note:** Ai-Thinker Ra-02/SX1278 modules are specified for 410–525 MHz and cannot operate at 865–868 MHz. The sketches use a conservative 433.92 MHz development setting. Confirm WPC authorization/type approval for the exact equipment and application before transmitting.

## Project contents

- `firmware/transmitter/` — sensor sampling and LoRa telemetry firmware.
- `firmware/receiver/` — LoRa receiver that prints NDJSON to USB Serial.
- `dashboard/` — offline Web Serial dashboard, charts, and attitude view.
- `docs/` — wiring, installation/testing, and radio compliance notes.

Start with [wiring](docs/WIRING.md), then [installation and testing](docs/INSTALLATION.md). Radio parameters and current official Indian rules are discussed in [RF compliance](docs/RF_COMPLIANCE.md).

## Data path

`BMP280 + MPU6050 + NEO-6M -> ESP8266 + Ra-02 -> LoRa -> ESP8266 receiver -> USB Serial (NDJSON) -> local browser dashboard`

The dashboard is static and has no runtime network dependency. Web Serial currently requires a compatible Chromium browser and a secure context; `http://localhost` qualifies. Open its local files through a local static server as described in the installation guide.

## Safety and limitations

Bench-test with the antenna connected, start at low legal transmit power, and verify the selected hardware configuration and applicable WPC equipment type approval before RF operation. A bare Ra-02 module's maximum power is not a permitted operating level. Do not use this project as a safety-critical flight instrument.

Both firmware sketches have been compiled. Receiver and transmitter firmware were flashed to their respective ESP8266 boards on COM5 in separate upload sessions, and each flash hash was verified. Radio startup and link tests remain unverified. See the installation guide for the verification details and bench procedure.
