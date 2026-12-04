/*
 * Prueba del sensor 7 en 1 (sin WiFi ni API).
 * Le pide los 7 registros en 2400, 4800 y 9600 baudios y muestra en cuál responde,
 * la trama recibida y los valores. Sirve para conocer la velocidad de fábrica del sensor
 * antes de poner MODO_EMULADOR = false en el firmware principal.
 * Cableado igual que el nodo: RO -> 16, DI -> 17, DE -> 4, RE -> 5, VCC del MAX485 -> 3V3.
 */
const int RX_SENSOR = 16, TX_SENSOR = 17, PIN_DE = 4, PIN_RE = 5;
const long VELOCIDADES[] = { 4800, 9600, 2400 };

uint16_t calcularCrc(const uint8_t* d, int n) {
  uint16_t crc = 0xFFFF;
  for (int i = 0; i < n; i++) {
    crc ^= d[i];
    for (int b = 0; b < 8; b++) crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : crc >> 1;
  }
  return crc;
}

void modoMax485(int nivel) { digitalWrite(PIN_DE, nivel); digitalWrite(PIN_RE, nivel); }

int pedir(long baudios, uint8_t* r) {
  Serial2.begin(baudios, SERIAL_8N1, RX_SENSOR, TX_SENSOR);
  delay(50);
  uint8_t p[8] = { 0x01, 0x03, 0x00, 0x00, 0x00, 0x07, 0, 0 };
  uint16_t crc = calcularCrc(p, 6); p[6] = crc & 0xFF; p[7] = crc >> 8;
  while (Serial2.available()) Serial2.read();
  modoMax485(HIGH); Serial2.write(p, 8); Serial2.flush(); modoMax485(LOW);
  int n = 0; unsigned long t = millis();
  while (n < 19 && millis() - t < 1000) if (Serial2.available()) r[n++] = Serial2.read();
  Serial2.end();
  return n;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_DE, OUTPUT); pinMode(PIN_RE, OUTPUT); modoMax485(LOW);
  delay(500);
  Serial.println("\n=== Prueba del sensor 7 en 1 ===");
}

// Eco: transmite con el receptor del MAX485 encendido (RE en bajo) y lee lo que vuelve por RO.
// Si vuelve la misma trama, el ESP32 y el MAX485 están bien cableados y alimentados.
void probarEco() {
  Serial2.begin(9600, SERIAL_8N1, RX_SENSOR, TX_SENSOR);
  delay(50);
  uint8_t p[4] = { 0xA5, 0x5A, 0x3C, 0xC3 }, r[4];
  while (Serial2.available()) Serial2.read();
  digitalWrite(PIN_RE, LOW); digitalWrite(PIN_DE, HIGH);
  Serial2.write(p, 4); Serial2.flush(); delay(5);
  digitalWrite(PIN_DE, LOW);
  int n = 0; unsigned long t = millis();
  while (n < 4 && millis() - t < 200) if (Serial2.available()) r[n++] = Serial2.read();
  Serial2.end();
  bool ok = n == 4 && memcmp(p, r, 4) == 0;
  Serial.printf("Eco del MAX485: %s (%d de 4 bytes)\n", ok ? "OK, ESP32 y MAX485 bien conectados" : "NO vuelve", n);
}

void loop() {
  probarEco();
  for (long v : VELOCIDADES) {
    uint8_t r[19];
    int n = pedir(v, r);
    Serial.printf("%5ld baudios: ", v);
    if (n == 0) { Serial.println("sin respuesta"); continue; }
    for (int i = 0; i < n; i++) Serial.printf("%02X ", r[i]);
    bool ok = n == 19 && r[0] == 0x01 && r[1] == 0x03 && calcularCrc(r, 17) == (r[17] | (r[18] << 8));
    if (!ok) { Serial.println(" <- trama incompleta o CRC malo"); continue; }
    auto reg = [&](int i) { return (int16_t)((r[3 + 2 * i] << 8) | r[4 + 2 * i]); };
    Serial.printf(" <- OK\n   humedad %.1f %% | temp %.1f C | CE %d uS/cm | pH %.1f | N %d  P %d  K %d mg/kg\n",
                  reg(0) / 10.0, reg(1) / 10.0, reg(2), reg(3) / 10.0, reg(4), reg(5), reg(6));
  }
  Serial.println();
  delay(3000);
}
