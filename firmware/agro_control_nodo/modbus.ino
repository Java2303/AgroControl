// Lectura del sensor 7 en 1 por Modbus RTU.
// El ESP32 es el maestro: pide un bloque de registros y el sensor (dirección 1) responde con sus valores.

// CRC-16 de Modbus: el que envía lo agrega al final y el que recibe lo recalcula para
// saber si la trama llegó sin errores.
uint16_t calcularCrc(const uint8_t* datos, int largo) {
  uint16_t crc = 0xFFFF;
  for (int i = 0; i < largo; i++) {
    crc ^= datos[i];
    for (int bit = 0; bit < 8; bit++) {
      if (crc & 1) crc = (crc >> 1) ^ 0xA001;
      else crc = crc >> 1;
    }
  }
  return crc;
}

void mostrarTrama(const char* texto, const uint8_t* trama, int largo) {
  Serial.print(texto);
  for (int i = 0; i < largo; i++) Serial.printf(" %02X", trama[i]);
  Serial.println();
}

// HIGH: el MAX485 transmite (DE activo, receptor apagado). LOW: escucha (DE apagado, RE activo en bajo).
void modoMax485(int nivel) {
  digitalWrite(PIN_DE, nivel);
  digitalWrite(PIN_RE, nivel);
}

// Lee "cantidad" registros desde "desde". Devuelve false si el sensor no responde, si avisa que el
// registro no existe o si el CRC no coincide.
bool leerRegistros(uint16_t desde, int cantidad, int16_t* valores) {
  uint8_t pedido[8] = { DIRECCION_SENSOR, LEER_REGISTROS, (uint8_t)(desde >> 8), (uint8_t)desde, 0x00, (uint8_t)cantidad, 0, 0 };
  uint16_t crc = calcularCrc(pedido, 6);
  pedido[6] = crc & 0xFF;
  pedido[7] = crc >> 8;

  while (Serial2.available()) Serial2.read();          // descarta restos de una trama anterior
  modoMax485(HIGH);                                     // MAX485 en modo transmitir
  Serial2.write(pedido, 8);
  Serial2.flush();
  modoMax485(LOW);                                      // vuelve a escuchar
  mostrarTrama("Pedido   >", pedido, 8);

  // Respuesta: dirección, función, cantidad de bytes, 2 bytes por registro y CRC
  const int largo = 5 + 2 * cantidad;
  uint8_t respuesta[5 + 2 * 8];
  int recibidos = 0;
  unsigned long inicio = millis();
  while (recibidos < largo && millis() - inicio < 1000) {
    if (Serial2.available()) respuesta[recibidos++] = Serial2.read();
    if (recibidos == 5 && respuesta[1] == (LEER_REGISTROS | 0x80)) break;   // respuesta de error (5 bytes)
  }

  if (recibidos == 0) {
    Serial.println("El sensor no responde: revisar cables y alimentación.");
    return false;
  }
  mostrarTrama("Respuesta<", respuesta, recibidos);
  if (recibidos == 5 && respuesta[1] == (LEER_REGISTROS | 0x80)) {
    Serial.printf("El sensor rechazó el pedido (código %d): revisar el mapa de registros.\n", respuesta[2]);
    return false;
  }
  if (recibidos < largo || respuesta[0] != DIRECCION_SENSOR || respuesta[1] != LEER_REGISTROS) {
    Serial.println("Respuesta incompleta o de otro dispositivo.");
    return false;
  }
  if (calcularCrc(respuesta, largo - 2) != (respuesta[largo - 2] | (respuesta[largo - 1] << 8))) {
    Serial.println("CRC incorrecto: la trama llegó dañada y se descarta.");
    return false;
  }
  for (int i = 0; i < cantidad; i++) valores[i] = (int16_t)((respuesta[3 + 2 * i] << 8) | respuesta[4 + 2 * i]);
  return true;
}

bool leerSensor(Lectura& lectura) {
  int16_t ph[1], suelo[4], npk[3];
  if (!leerRegistros(REG_PH, 1, ph)) return false;
  delay(20);                                            // pausa entre pedidos que pide Modbus RTU
  if (!leerRegistros(REG_HUMEDAD, 4, suelo)) return false;
  delay(20);
  if (!leerRegistros(REG_NPK, 3, npk)) return false;

  // Escalas del sensor: humedad y temperatura vienen x 10, pH x 100
  lectura.humedad       = suelo[0] / 10.0;
  lectura.temperatura   = suelo[1] / 10.0;
  lectura.conductividad = suelo[3];
  lectura.ph            = ph[0] / 100.0;
  lectura.nitrogeno     = npk[0];
  lectura.fosforo       = npk[1];
  lectura.potasio       = npk[2];
  return true;
}
