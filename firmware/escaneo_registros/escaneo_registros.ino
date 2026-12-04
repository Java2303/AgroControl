/*
 * Escaneo de registros del sensor 7 en 1 (9600 baudios, dirección 1).
 * Lee un registro por vez del 0x0000 al 0x0040 y muestra los que existen con su valor.
 * Sirve para descubrir el mapa de registros cuando el sensor no usa el de la hoja de datos.
 */
const int RX_SENSOR = 16, TX_SENSOR = 17, PIN_DE = 4, PIN_RE = 5;

uint16_t calcularCrc(const uint8_t* d, int n) {
  uint16_t crc = 0xFFFF;
  for (int i = 0; i < n; i++) {
    crc ^= d[i];
    for (int b = 0; b < 8; b++) crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : crc >> 1;
  }
  return crc;
}

// Devuelve el valor del registro, -1 si el sensor dice que no existe, -2 si no responde.
long leerRegistro(uint16_t reg) {
  uint8_t p[8] = { 0x01, 0x03, (uint8_t)(reg >> 8), (uint8_t)reg, 0x00, 0x01, 0, 0 };
  uint16_t crc = calcularCrc(p, 6); p[6] = crc & 0xFF; p[7] = crc >> 8;
  while (Serial2.available()) Serial2.read();
  digitalWrite(PIN_DE, HIGH); digitalWrite(PIN_RE, HIGH);
  Serial2.write(p, 8); Serial2.flush();
  digitalWrite(PIN_DE, LOW); digitalWrite(PIN_RE, LOW);
  uint8_t r[7]; int n = 0; unsigned long t = millis();
  while (n < 7 && millis() - t < 300) {
    if (Serial2.available()) r[n++] = Serial2.read();
    if (n == 5 && r[1] == 0x83) break;
  }
  if (n == 5 && r[1] == 0x83) return -1;
  if (n < 7 || calcularCrc(r, 5) != (r[5] | (r[6] << 8))) return -2;
  return (r[3] << 8) | r[4];
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_DE, OUTPUT); pinMode(PIN_RE, OUTPUT);
  digitalWrite(PIN_DE, LOW); digitalWrite(PIN_RE, LOW);
  Serial2.begin(9600, SERIAL_8N1, RX_SENSOR, TX_SENSOR);
  delay(500);
}

void loop() {
  Serial.println("\n=== Escaneo de registros 0x0000 a 0x0040 ===");
  for (uint16_t reg = 0; reg <= 0x40; reg++) {
    long v = leerRegistro(reg);
    if (v >= 0) Serial.printf("REG 0x%04X = %ld\n", reg, v);
    delay(60);
  }
  Serial.println("=== fin ===");
  delay(5000);
}
