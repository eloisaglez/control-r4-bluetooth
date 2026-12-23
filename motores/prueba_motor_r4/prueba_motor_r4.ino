// Prueba de motor con la Arduino UNO R4 WiFi por BLE
//
// La aplicación (BLE Controller o la web) envía una letra:
//   A = avanzar, R = retroceder, P = parar
// Valen también en minúscula. El 0 también para.
//
// Se puede probar SIN motor y sin conectar nada. La matriz muestra la letra
// de lo que está haciendo (A, R o P) y el LED naranja hace esto:
//   avanzar = fijo, retroceder = parpadeando, parar = apagado
// También se ve en el Monitor Serie (115200).
//
// Si se desconecta el Bluetooth, el motor se para.
//
// Conexiones del motor (más adelante, SIEMPRE con un driver, nunca directo
// a la placa):
//   pin 5 -> entrada 1 del driver (IN1)
//   pin 6 -> entrada 2 del driver (IN2)
//   GND de la placa -> GND del driver
//
// Necesita la librería ArduinoBLE. La de la matriz y WDT ya vienen con la
// placa.

#include <ArduinoBLE.h>
#include "Arduino_LED_Matrix.h"
#include <WDT.h>

const int PIN_IN1 = 5;
const int PIN_IN2 = 6;

const int PAUSA_CAMBIO = 300;                // ms parado antes de cambiar de sentido
const unsigned long CADA_REVISION = 1000;    // ms entre revisiones del Bluetooth

ArduinoLEDMatrix matrix;

BLEService servicio("19B10000-E8F2-537E-4F6C-D104768A1214");
BLEByteCharacteristic caract("19B10001-E8F2-537E-4F6C-D104768A1214",
                             BLERead | BLEWrite | BLEWriteWithoutResponse);

char nombre[20];     // global: ArduinoBLE guarda el puntero, no una copia
char pedido = 'P';   // última orden recibida por Bluetooth
char actual = 'P';   // lo que está haciendo el motor ahora
unsigned long ultimaRevision = 0;

// Dibujos de la matriz: 8 filas de 12 LED (1 = encendido)
uint8_t LETRA_A[8][12] = {
  {0,0,0,0,0,1,1,0,0,0,0,0},
  {0,0,0,0,1,0,0,1,0,0,0,0},
  {0,0,0,1,0,0,0,0,1,0,0,0},
  {0,0,0,1,0,0,0,0,1,0,0,0},
  {0,0,0,1,1,1,1,1,1,0,0,0},
  {0,0,0,1,0,0,0,0,1,0,0,0},
  {0,0,0,1,0,0,0,0,1,0,0,0},
  {0,0,0,1,0,0,0,0,1,0,0,0}
};
uint8_t LETRA_R[8][12] = {
  {0,0,0,1,1,1,1,1,0,0,0,0},
  {0,0,0,1,0,0,0,0,1,0,0,0},
  {0,0,0,1,0,0,0,0,1,0,0,0},
  {0,0,0,1,1,1,1,1,0,0,0,0},
  {0,0,0,1,0,1,0,0,0,0,0,0},
  {0,0,0,1,0,0,1,0,0,0,0,0},
  {0,0,0,1,0,0,0,1,0,0,0,0},
  {0,0,0,1,0,0,0,0,1,0,0,0}
};
uint8_t LETRA_P[8][12] = {
  {0,0,0,1,1,1,1,1,0,0,0,0},
  {0,0,0,1,0,0,0,0,1,0,0,0},
  {0,0,0,1,0,0,0,0,1,0,0,0},
  {0,0,0,1,1,1,1,1,0,0,0,0},
  {0,0,0,1,0,0,0,0,0,0,0,0},
  {0,0,0,1,0,0,0,0,0,0,0,0},
  {0,0,0,1,0,0,0,0,0,0,0,0},
  {0,0,0,1,0,0,0,0,0,0,0,0}
};

void mover(char orden) {
  digitalWrite(PIN_IN1, orden == 'A' ? HIGH : LOW);
  digitalWrite(PIN_IN2, orden == 'R' ? HIGH : LOW);
  actual = orden;

  if (orden == 'A') {
    matrix.renderBitmap(LETRA_A, 8, 12);
    Serial.println("Motor: AVANZAR");
  } else if (orden == 'R') {
    matrix.renderBitmap(LETRA_R, 8, 12);
    Serial.println("Motor: RETROCEDER");
  } else {
    matrix.renderBitmap(LETRA_P, 8, 12);
    Serial.println("Motor: PARADO");
  }
}

// Se llama cuando la aplicación envía algo. Solo cuenta el primer carácter.
void alEscribir(BLEDevice central, BLECharacteristic c) {
  byte valor = caract.value();
  char letra = toupper(valor);

  if (letra == 'A' || letra == 'R' || letra == 'P') {
    pedido = letra;
    Serial.print("Recibido: ");
    Serial.println(letra);
  } else if (letra == '0' || letra == 0) {
    pedido = 'P';
    Serial.println("Recibido: 0 (parar)");
  } else {
    Serial.print("Recibido: codigo ");
    Serial.print(valor);
    Serial.println(", no lo conozco y no hago nada");
  }
}

// Se llama cuando se pierde la conexión
void alDesconectar(BLEDevice central) {
  pedido = 'P';
  Serial.println("Desconectado: paro el motor");
  BLE.advertise();   // vuelve a anunciarse
}

// Intenta arrancar el Bluetooth hasta que funcione
void iniciarBLE() {
  while (!BLE.begin()) {
    Serial.println("El Bluetooth no arranca, lo intento otra vez");
    for (int i = 0; i < 10; i++) {   // 2 s de parpadeo rápido = error
      digitalWrite(LED_BUILTIN, i % 2);
      delay(200);
    }
    BLE.end();
  }
  digitalWrite(LED_BUILTIN, LOW);
}

// En esta placa el Bluetooth va en otro chip. Si ese chip se cuelga o se
// reinicia, no avisa de la desconexión y el motor seguiría en marcha.
// Por eso se le pregunta cada segundo: si no contesta, para y reinicia.
void revisarBluetooth() {
  if (millis() - ultimaRevision < CADA_REVISION) return;
  ultimaRevision = millis();

  if (BLE.connected() && BLE.rssi() == 127 && BLE.connected()) {   // 127 = sin respuesta
    mover('P');
    Serial.println("El Bluetooth no contesta: paro y reinicio la placa");
    delay(100);
    NVIC_SystemReset();
  }
}

void setup() {
  // Lo primero, el motor parado
  pinMode(PIN_IN1, OUTPUT);
  pinMode(PIN_IN2, OUTPUT);
  digitalWrite(PIN_IN1, LOW);
  digitalWrite(PIN_IN2, LOW);
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);

  iniciarBLE();

  // Nombre distinto en cada placa: R4-MOTOR-xxxx (final de su dirección BLE)
  String dir = BLE.address();   // p. ej. "34:85:18:aa:bb:cc"
  dir.replace(":", "");
  dir.toUpperCase();
  snprintf(nombre, sizeof(nombre), "R4-MOTOR-%s", dir.substring(8).c_str());

  BLE.setDeviceName(nombre);
  BLE.setLocalName(nombre);
  BLE.setAdvertisedService(servicio);   // la web busca la placa por el servicio
  servicio.addCharacteristic(caract);
  BLE.addService(servicio);
  BLE.setEventHandler(BLEDisconnected, alDesconectar);
  caract.setEventHandler(BLEWritten, alEscribir);
  caract.writeValue('P');

  matrix.begin();   // la matriz, después del Bluetooth
  mover('P');

  BLE.advertise();
  Serial.print("Listo. Me llamo ");
  Serial.println(nombre);

  // Vigilante: si el programa se queda atascado 5 s, la placa se reinicia
  // y el motor se para.
  WDT.begin(5000);
}

void loop() {
  WDT.refresh();   // "sigo funcionando"
  BLE.poll();      // atiende el Bluetooth
  revisarBluetooth();

  if (pedido != actual) {
    if (pedido != 'P' && actual != 'P') {
      // Cambio de sentido: primero para y espera un poco.
      // Después el loop vuelve a mirar cuál es la última orden.
      mover('P');
      delay(PAUSA_CAMBIO);
      return;
    }
    mover(pedido);
  }

  // LED: fijo al avanzar, parpadea al retroceder, apagado si está parado
  bool encendido = (actual == 'A') || (actual == 'R' && (millis() / 200) % 2 == 0);
  digitalWrite(LED_BUILTIN, encendido ? HIGH : LOW);
}
