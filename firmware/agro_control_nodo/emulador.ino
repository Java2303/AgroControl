// EMULADOR: imita al sensor cuando no esta conectado (solo para pruebas)
// corre en el otro nucleo del ESP32, recibe el pedido, revisa el CRC y responde igual que el sensor real
// los valores no son mediciones, cambian un poquito en cada pedido
// los puertos se unen por dentro del chip, no hacen falta cables

#include <esp_rom_gpio.h>
#include <soc/gpio_sig_map.h>
#include <soc/io_mux_reg.h>
#include <soc/gpio_periph.h>

const int TX_EMULADOR = 27;
const int RX_EMULADOR = 26;

// los mismos registros que el sensor real
struct RegistroEmulado { uint16_t direccion; int valor, minimo, maximo, paso; };
RegistroEmulado registrosEmulados[] = {
  { 0x0006, 640, 550, 720, 5 },     // pH x 100
  { 0x0012, 523, 380, 700, 15 },    // humedad x 10
  { 0x0013, 248, 200, 310, 4 },     // temperatura x 10
  { 0x0014, 0, 0, 0, 0 },           // sin uso
  { 0x0015, 430, 250, 700, 20 },    // conductividad
  { 0x001E, 96, 60, 150, 4 },       // nitrógeno
  { 0x001F, 58, 35, 85, 2 },        // fósforo
  { 0x0020, 141, 90, 210, 5 },      // potasio
};
const int TOTAL_EMULADOS = sizeof(registrosEmulados) / sizeof(registrosEmulados[0]);

void iniciarEmulador() {
  Serial1.begin(9600, SERIAL_8N1, RX_EMULADOR, TX_EMULADOR);

  PIN_INPUT_ENABLE(GPIO_PIN_MUX_REG[TX_SENSOR]);
  PIN_INPUT_ENABLE(GPIO_PIN_MUX_REG[TX_EMULADOR]);
  esp_rom_gpio_connect_out_signal(TX_SENSOR, U2TXD_OUT_IDX, false, false);
  esp_rom_gpio_connect_out_signal(TX_EMULADOR, U1TXD_OUT_IDX, false, false);
  esp_rom_gpio_connect_in_signal(TX_SENSOR, U1RXD_IN_IDX, false);
  esp_rom_gpio_connect_in_signal(TX_EMULADOR, U2RXD_IN_IDX, false);

  randomSeed(esp_random());
  xTaskCreatePinnedToCore(tareaEmulador, "emulador", 4096, nullptr, 1, nullptr, 0);
}

// busca el registro en la tabla, -1 si no existe
int buscarRegistro(uint16_t direccion) {
  for (int i = 0; i < TOTAL_EMULADOS; i++) if (registrosEmulados[i].direccion == direccion) return i;
  return -1;
}

void responderPedido(const uint8_t* pedido) {
  int desde = (pedido[2] << 8) | pedido[3];
  int cantidad = (pedido[4] << 8) | pedido[5];
  uint8_t respuesta[5 + 2 * 8];
  bool existe = cantidad >= 1 && cantidad <= 8;
  for (int i = 0; existe && i < cantidad; i++) existe = buscarRegistro(desde + i) >= 0;

  respuesta[0] = DIRECCION_SENSOR;
  if (!existe) {                                     // si no existe responde error, igual que el sensor real
    respuesta[1] = LEER_REGISTROS | 0x80;
    respuesta[2] = 0x02;
    uint16_t crc = calcularCrc(respuesta, 3);
    respuesta[3] = crc & 0xFF; respuesta[4] = crc >> 8;
    Serial1.write(respuesta, 5);
    return;
  }
  respuesta[1] = LEER_REGISTROS;
  respuesta[2] = 2 * cantidad;
  for (int i = 0; i < cantidad; i++) {
    RegistroEmulado* r = &registrosEmulados[buscarRegistro(desde + i)];
    r->valor = constrain(r->valor + random(-r->paso, r->paso + 1), r->minimo, r->maximo);
    respuesta[3 + 2 * i] = r->valor >> 8;
    respuesta[4 + 2 * i] = r->valor & 0xFF;
  }
  uint16_t crc = calcularCrc(respuesta, 3 + 2 * cantidad);
  respuesta[3 + 2 * cantidad] = crc & 0xFF;
  respuesta[4 + 2 * cantidad] = crc >> 8;
  Serial1.write(respuesta, 5 + 2 * cantidad);
}

void tareaEmulador(void*) {
  uint8_t pedido[8];
  int recibidos = 0;
  unsigned long ultimoByte = 0;

  while (true) {
    while (Serial1.available()) {
      if (millis() - ultimoByte > 50) recibidos = 0;  // una pausa marca el inicio de un pedido nuevo
      ultimoByte = millis();
      uint8_t b = Serial1.read();
      if (recibidos < 8) pedido[recibidos++] = b;
    }
    if (recibidos == 8 && millis() - ultimoByte > 5) {
      uint16_t crcRecibido = pedido[6] | (pedido[7] << 8);
      bool valido = pedido[0] == DIRECCION_SENSOR && pedido[1] == LEER_REGISTROS && calcularCrc(pedido, 6) == crcRecibido;
      if (valido) responderPedido(pedido);
      recibidos = 0;
    }
    vTaskDelay(1);
  }
}
