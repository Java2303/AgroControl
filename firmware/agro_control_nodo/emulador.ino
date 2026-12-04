// EMULADOR DEL SENSOR (solo para pruebas, mientras el sensor 7 en 1 no está conectado)
//
// Corre en el segundo núcleo del ESP32 y se comporta como el sensor: recibe el pedido Modbus por
// el puerto Serial1, comprueba su CRC y responde con los registros pedidos, con el mismo mapa que el sensor real. Así se prueba todo el camino
// (pedido, CRC, escalas, envío a la API) con el mismo código que leerá el sensor real.
// Los valores no son mediciones: parten de un punto típico y cambian un poco en cada pedido.
// Al conectar el sensor se pone MODO_EMULADOR = false y esta pestaña deja de usarse.
//
// Unión con el maestro por dentro del chip (no hacen falta cables): la salida TX de cada puerto
// se conecta también a la entrada RX del otro, TX2 (17) -> RX1 y TX1 (27) -> RX2.

#include <esp_rom_gpio.h>
#include <soc/gpio_sig_map.h>
#include <soc/io_mux_reg.h>
#include <soc/gpio_periph.h>

const int TX_EMULADOR = 27;
const int RX_EMULADOR = 26;

// Mismo mapa de registros que el sensor real; el valor inicial es un punto típico y cambia un poco en cada pedido.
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

// Posición del registro en la tabla, o -1 si el sensor no lo tiene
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
  if (!existe) {                                     // igual que el sensor: error 2, "dirección no válida"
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
