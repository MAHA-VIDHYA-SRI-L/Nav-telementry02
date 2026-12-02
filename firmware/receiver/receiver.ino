/* Telemetry-only LoRa receiver. Forwards received packet payloads as NDJSON over USB. */
#include <SPI.h>
#include <LoRa.h>

static const long RF_FREQUENCY_HZ = 433920000L; // Must match transmitter and authorized setup.
static const uint8_t PIN_LORA_CS = D8;
static const uint8_t PIN_LORA_RST = D0;
static const int PIN_LORA_DIO0 = -1; // Polling mode; DIO0 wiring is not required.

void setup() {
  Serial.begin(115200);
  delay(100);
  pinMode(PIN_LORA_CS, OUTPUT);
  digitalWrite(PIN_LORA_CS, HIGH);
  LoRa.setPins(PIN_LORA_CS, PIN_LORA_RST, PIN_LORA_DIO0);
  if (!LoRa.begin(RF_FREQUENCY_HZ)) {
    Serial.println(F("{\"type\":\"status\",\"ok\":false,\"error\":\"lora_init\"}"));
    while (true) delay(1000);
  }
  LoRa.setSignalBandwidth(125E3);
  LoRa.setSpreadingFactor(7);
  LoRa.setCodingRate4(5);
  LoRa.enableCrc();
  Serial.println(F("{\"type\":\"status\",\"ok\":true,\"role\":\"receiver\"}"));
}

void loop() {
  int packetSize = LoRa.parsePacket();
  if (!packetSize) { yield(); return; }
  char payload[384];
  size_t used = 0;
  while (LoRa.available()) {
    int c = LoRa.read();
    if (c < 0 || c == '\r' || c == '\n') continue;
    // Permit only complete JSON-like telemetry payloads; reject control bytes/overflow.
    if (c < 0x20 || used >= sizeof(payload) - 1) { used = 0; while (LoRa.available()) LoRa.read(); break; }
    payload[used++] = (char)c;
  }
  if (used && payload[0] == '{' && payload[used - 1] == '}') {
    payload[used] = '\0';
    Serial.println(payload);
  } else {
    Serial.println(F("{\"type\":\"status\",\"ok\":false,\"error\":\"invalid_packet\"}"));
  }
}
