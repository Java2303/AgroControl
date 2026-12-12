/*
 * Agro Control - nodo IoT del lote

 * Cada 20 segundos el sensor ESP32 piede los datos al sensor de suelo,
 * ve que todo llegue bien con el reglamento CRC y la envía a la API con la clave del dispositivo.
 */
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <time.h>
#include "secretos.h"

//Configuración
const char* API_URL = "https://agro-control-api.onrender.com/api/telemetria";
const unsigned long INTERVALO_MS = 20000;

// true imita al sensor y false es el sensor real.
const bool MODO_EMULADOR = false;

//pines
const int RX_SENSOR = 16; //este recibe
const int TX_SENSOR = 17; //este envia
const int PIN_DE = 4; //estos dos cambian entre hablar y escuchar
const int PIN_RE = 5;

//Modbus
const uint8_t DIRECCION_SENSOR = 0x01; // número del sensor en el cable, viene de fábrica en 1
const uint8_t LEER_REGISTROS = 0x03;// leer los  registros
//Esto es lo que mide el sensor de suelo.
const uint16_t REG_PH = 0x0006;
const uint16_t REG_HUMEDAD = 0x0012;
const uint16_t REG_NPK = 0x001E;

struct Lectura {
  float humedad, temperatura, conductividad, ph, nitrogeno, fosforo, potasio;
};

void setup() {
  Serial.begin(115200);
  delay(500);

  pinMode(PIN_DE, OUTPUT);
  pinMode(PIN_RE, OUTPUT);
  modoMax485(LOW);
  Serial2.begin(9600, SERIAL_8N1, RX_SENSOR, TX_SENSOR);

  if (MODO_EMULADOR) iniciarEmulador();

  WiFi.mode(WIFI_STA);
  WiFi.STA.begin();
  Serial.println("\n=== Agro Control - nodo IoT ===");
  Serial.printf("MAC: %s  (vincularla en Parcelas > Sensor del Lote)\n", WiFi.macAddress().c_str());
  Serial.println(MODO_EMULADOR ? "Modo: emulador (sensor no conectado)" : "Modo: sensor 7 en 1 por RS485");

  conectarWifi();
  configTime(0, 0, "pool.ntp.org");//la hora que mide
}

void loop() {
  static unsigned long ultimoEnvio = 0;
  if (ultimoEnvio != 0 && millis() - ultimoEnvio < INTERVALO_MS) return;
  ultimoEnvio = millis();

  if (strlen(DEVICE_TOKEN) == 0) {
    Serial.println("Falta DEVICE_TOKEN en secretos.h: vincule el sensor en la web y copie la clave.");
    return;
  }

  Lectura lectura;
  if (!leerSensor(lectura)) return;// si la lectura falla, no se envía nada

  Serial.printf("Lectura: humedad %.1f %% | temp %.1f C | CE %.0f uS/cm | pH %.1f | N %.0f  P %.0f  K %.0f mg/kg\n",
                lectura.humedad, lectura.temperatura, lectura.conductividad, lectura.ph,
                lectura.nitrogeno, lectura.fosforo, lectura.potasio);

  conectarWifi();
  if (WiFi.status() == WL_CONNECTED) enviarLectura(lectura);
}