// Control de un ESP32 (ESP32-WROOM-32D y similares) por Bluetooth LE
// Valor recibido (1 byte): bit 0 = LED 1, bit 1 = LED 2
//   0 = todo apagado, 1 = LED 1, 2 = LED 2, 3 = los dos
// Usa los mismos UUID que el sketch de la UNO R4, así que sirve la misma web.
//
// No hay que instalar ninguna librería: el Bluetooth viene con el paquete
// de placas "esp32" de Espressif (versión 3.x o 4.x).
// NO uses la librería ArduinoBLE en este sketch.
//
// Qué modelos de ESP32 sirven:
//   Este sketch usa Bluetooth LE (BLE), no Bluetooth clásico.
//   Tienen BLE: ESP32 original (WROOM-32), S3, C3 y C6. El S2 no tiene Bluetooth.
//   Está probado solo en un ESP32 original. En otros modelos, comprueba en el
//   esquema de la placa qué pines puedes usar y cambia PIN_LED1 y PIN_LED2.
//
// Conexiones:
//   LED 1: GPIO4 -> resistencia de 220 ohmios -> pata larga del LED;
//          pata corta del LED -> GND
//   LED 2 (opcional): GPIO2. Muchas placas ESP32 llevan ahí un LED integrado.
//          Si la tuya no lo tiene, puedes conectar otro LED igual que el LED 1.

const int PIN_LED1 = 4;
const int PIN_LED2 = 2;   // opcional

#define UUID_SERVICIO "19B10000-E8F2-537E-4F6C-D104768A1214"
#define UUID_CARACT   "19B10001-E8F2-537E-4F6C-D104768A1214"

void aplicar(uint8_t v) {
  digitalWrite(PIN_LED1, (v & 1) ? HIGH : LOW);   // bit 0: LED 1
  digitalWrite(PIN_LED2, (v & 2) ? HIGH : LOW);   // bit 1: LED 2
}

// Se llama cuando el móvil escribe un valor
void alEscribir(uint8_t v) {
  aplicar(v);
  Serial.printf("Recibido: %d\n", v);
}

// Se llama cuando el móvil se desconecta
void alDesconectar() {
  aplicar(0);   // apaga todo
  Serial.println("Desconectado");
}

// ---------------------------------------------------------------------------
// Bluetooth. La librería BLE cambió por completo en la versión 4 del paquete
// "esp32", así que hay dos variantes. El compilador elige solo la que toca:
// no hace falta cambiar nada aquí.
// ---------------------------------------------------------------------------
#if ESP_ARDUINO_VERSION_MAJOR >= 4

#include <BLE.h>

bool iniciarBluetooth(const char *nombre) {
  if (!BLE.begin(nombre)) return false;

  BLEServer servidor = BLE.createServer();
  servidor.onDisconnect([](BLEServer s, const BLEConnInfo &conn, uint8_t motivo) {
    alDesconectar();   // la librería vuelve a anunciarse sola
  });

  BLEService servicio = servidor.createService(BLEUUID(UUID_SERVICIO));
  BLECharacteristic caract = servicio.createCharacteristic(
      BLEUUID(UUID_CARACT),
      BLEProperty::Read | BLEProperty::Write | BLEProperty::WriteNR,
      BLEPermission::ReadWriteOpen);
  uint8_t inicial = 0;
  caract.setValue(&inicial, 1);
  caract.onWrite([](BLECharacteristic c, const BLEConnInfo &conn) {
    size_t largo = 0;
    const uint8_t *datos = c.getValue(&largo);
    if (largo > 0) alEscribir(datos[0]);
  });
  if (!servidor.start()) return false;

  // La web busca la placa por el servicio, así que hay que anunciarlo
  BLEAdvertising anuncio = BLE.getAdvertising();
  anuncio.addServiceUUID(BLEUUID(UUID_SERVICIO));
  return (bool)anuncio.start();
}

#else   // versión 3.x

#include <BLEDevice.h>
#include <BLEServer.h>

class AlEscribir : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *c) override {
    if (c->getLength() > 0) alEscribir(c->getData()[0]);
  }
};

class AlConectar : public BLEServerCallbacks {
  void onDisconnect(BLEServer *s) override {
    alDesconectar();
    BLEDevice::startAdvertising();   // vuelve a anunciarse
  }
};

bool iniciarBluetooth(const char *nombre) {
  BLEDevice::init(nombre);
  BLEServer *servidor = BLEDevice::createServer();
  servidor->setCallbacks(new AlConectar());

  BLEService *servicio = servidor->createService(UUID_SERVICIO);
  BLECharacteristic *caract = servicio->createCharacteristic(
      UUID_CARACT,
      BLECharacteristic::PROPERTY_READ |
      BLECharacteristic::PROPERTY_WRITE |
      BLECharacteristic::PROPERTY_WRITE_NR);
  uint8_t inicial = 0;
  caract->setValue(&inicial, 1);
  caract->setCallbacks(new AlEscribir());
  servicio->start();

  // La web busca la placa por el servicio, así que hay que anunciarlo
  BLEAdvertising *anuncio = BLEDevice::getAdvertising();
  anuncio->addServiceUUID(UUID_SERVICIO);
  anuncio->setScanResponse(true);    // el nombre va en la respuesta
  BLEDevice::startAdvertising();
  return true;
}

#endif
// ---------------------------------------------------------------------------

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED1, OUTPUT);
  pinMode(PIN_LED2, OUTPUT);
  aplicar(0);

  // Nombre distinto en cada placa: ESP32-LED-xxxx (final de su dirección MAC)
  uint64_t mac = ESP.getEfuseMac();
  char nombre[20];
  snprintf(nombre, sizeof(nombre), "ESP32-LED-%02X%02X",
           (unsigned)((mac >> 32) & 0xFF), (unsigned)((mac >> 40) & 0xFF));

  if (iniciarBluetooth(nombre)) {
    Serial.print("Listo. Me llamo ");
    Serial.println(nombre);
  } else {
    Serial.println("Error: no arranca el Bluetooth. Pulsa EN para reiniciar.");
  }
}

void loop() {
  delay(100);   // el Bluetooth funciona solo, en segundo plano
}
