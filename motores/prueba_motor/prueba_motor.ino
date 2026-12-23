// Prueba de motor con un ESP32 (ESP32-WROOM-32D y similares) por BLE
//
// La aplicación (BLE Controller o la web) envía una letra:
//   A = avanzar, R = retroceder, P = parar
// Valen también en minúscula. El 0 también para.
//
// Se puede probar SIN motor, mirando el LED y el Monitor Serie (115200):
//   avanzar = LED fijo, retroceder = LED parpadeando, parar = LED apagado
//
// Si se desconecta el Bluetooth, el motor se para.
//
// Conexiones:
//   LED: GPIO4 -> resistencia de 220 ohmios -> pata larga; pata corta -> GND
//   Motor (más adelante, SIEMPRE con un driver, nunca directo a la placa):
//     GPIO26 -> entrada 1 del driver (IN1)
//     GPIO27 -> entrada 2 del driver (IN2)
//     GND de la placa -> GND del driver
//
// No hay que instalar ninguna librería: el Bluetooth viene con el paquete
// de placas "esp32" de Espressif (versión 3.x o 4.x).

const int PIN_LED = 4;
const int PIN_IN1 = 26;
const int PIN_IN2 = 27;

const int PAUSA_CAMBIO = 300;   // ms parado antes de cambiar de sentido

#define UUID_SERVICIO "19B10000-E8F2-537E-4F6C-D104768A1214"
#define UUID_CARACT   "19B10001-E8F2-537E-4F6C-D104768A1214"

volatile char pedido = 'P';   // última orden recibida por Bluetooth
char actual = 'P';            // lo que está haciendo el motor ahora

void mover(char orden) {
  digitalWrite(PIN_IN1, orden == 'A' ? HIGH : LOW);
  digitalWrite(PIN_IN2, orden == 'R' ? HIGH : LOW);
  actual = orden;

  if (orden == 'A') Serial.println("Motor: AVANZAR");
  else if (orden == 'R') Serial.println("Motor: RETROCEDER");
  else Serial.println("Motor: PARADO");
}

// Se llama cuando la aplicación envía algo. Solo cuenta el primer carácter.
void alEscribir(const uint8_t *datos, size_t largo) {
  if (largo == 0) return;
  char letra = toupper(datos[0]);

  if (letra == 'A' || letra == 'R' || letra == 'P') {
    pedido = letra;
    Serial.printf("Recibido: %c\n", letra);
  } else if (letra == '0' || letra == 0) {
    pedido = 'P';
    Serial.println("Recibido: 0 (parar)");
  } else {
    Serial.printf("Recibido: codigo %d, no lo conozco y no hago nada\n", datos[0]);
  }
}

// Se llama cuando se pierde la conexión
void alDesconectar() {
  pedido = 'P';
  Serial.println("Desconectado: paro el motor");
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
  uint8_t inicial = 'P';
  caract.setValue(&inicial, 1);
  caract.onWrite([](BLECharacteristic c, const BLEConnInfo &conn) {
    size_t largo = 0;
    const uint8_t *datos = c.getValue(&largo);
    alEscribir(datos, largo);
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
    alEscribir(c->getData(), c->getLength());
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
  uint8_t inicial = 'P';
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
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_IN1, OUTPUT);
  pinMode(PIN_IN2, OUTPUT);
  mover('P');

  // Nombre distinto en cada placa: ESP32-MOTOR-xxxx (final de su dirección MAC)
  uint64_t mac = ESP.getEfuseMac();
  char nombre[24];
  snprintf(nombre, sizeof(nombre), "ESP32-MOTOR-%02X%02X",
           (unsigned)((mac >> 32) & 0xFF), (unsigned)((mac >> 40) & 0xFF));

  if (iniciarBluetooth(nombre)) {
    Serial.print("Listo. Me llamo ");
    Serial.println(nombre);
  } else {
    Serial.println("Error: no arranca el Bluetooth. Pulsa EN para reiniciar.");
  }
}

void loop() {
  char orden = pedido;

  if (orden != actual) {
    if (orden != 'P' && actual != 'P') {
      // Cambio de sentido: primero para y espera un poco.
      // Después el loop vuelve a mirar cuál es la última orden.
      mover('P');
      delay(PAUSA_CAMBIO);
      return;
    }
    mover(orden);
  }

  // LED: fijo al avanzar, parpadea al retroceder, apagado si está parado
  bool encendido = (actual == 'A') || (actual == 'R' && (millis() / 200) % 2 == 0);
  digitalWrite(PIN_LED, encendido ? HIGH : LOW);

  delay(10);
}
