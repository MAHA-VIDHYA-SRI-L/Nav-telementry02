# Installation and bench verification

## Toolchain

1. Install Arduino IDE 2.x or Arduino CLI and add the ESP8266 board package from the maintained ESP8266 Arduino core project.
2. Select **NodeMCU 1.0 (ESP-12E Module)** for both boards.
3. Install these Arduino libraries through Library Manager:
   - LoRa by Sandeep Mistry
   - TinyGPSPlus by Mikal Hart
   - Adafruit BMP280 Library (and Adafruit Unified Sensor)
   - Adafruit MPU6050 (and Adafruit Unified Sensor)
4. Connect the transmitter wiring in [WIRING.md](WIRING.md). Attach the LoRa antenna before transmitting.
5. Open `firmware/transmitter/transmitter.ino`, verify compile-time frequency and pins, then compile and upload. The transmitter sends only telemetry.
6. Open `firmware/receiver/receiver.ino`, use matching radio settings, compile and upload the second NodeMCU.
7. Open the receiver Serial Monitor at **115200 baud** and confirm it prints one JSON record per received packet.

## Dashboard

Web Serial requires a supported Chromium browser and a secure context. For an entirely local launch, use a local static server, for example from the workspace root:

```sh
python -m http.server 8000 --directory dashboard
```

Open `http://localhost:8000` and press **Connect**. Choose the receiver's USB serial port and accept the browser prompt. This static server and dashboard need no external network access. Disconnect the Serial Monitor first because only one application can hold the serial port at a time.

## Staged bench test

1. **Unpowered wiring review:** verify all GNDs, 3.3 V polarity, no 5 V logic, I²C addresses, boot-strap levels, and antenna connection.
2. **Sensor stage:** power transmitter with radio removed/disabled if practical. Confirm BMP280 and MPU6050 initialize and GPS eventually reports a fix outdoors. A no-fix state is normal indoors.
3. **Receiver stage:** power receiver, attach antenna, open Serial Monitor, and confirm receiver boot line and `status` records.
4. **Link stage:** power transmitter and receiver with antennas connected and a clear bench separation. Confirm monotonically increasing sequence numbers and `type: "telemetry"` NDJSON lines.
5. **Dashboard stage:** close Serial Monitor, connect from localhost, confirm live fields/charts update and disconnect/reconnect works.
6. **Attitude check:** rotate the sensor slowly about each axis and verify roll/pitch/yaw direction. MPU6050 is not a calibrated navigation-grade IMU; yaw drifts and linear acceleration corrupts simple fusion.
7. **Range/RF stage:** only after confirming current WPC rules and the exact device's authorization; use a suitable test setup and measure output/airtime. Keep transmissions within authorized limits.

## Verification status

Both sketches compiled for `esp8266:esp8266:nodemcuv2` with ESP8266 core 3.1.2 and LoRa library 0.8.0. Receiver firmware was uploaded to the earlier ESP8266EX board on COM5 and its flash hash verified. After that board was disconnected and the transmitter board connected on COM5, transmitter firmware was compiled and uploaded; its flash hash was also verified. The two upload sessions identified different ESP8266 chip MAC addresses, consistent with the two requested boards. The transmitter build used 95% of the reported IRAM budget. Startup messages were not captured, so radio/sensor initialization and telemetry reception have not been confirmed. No sensor, radio-link, rail-stability, or RF compliance testing has been performed. Browser dashboard has no external library dependencies.
