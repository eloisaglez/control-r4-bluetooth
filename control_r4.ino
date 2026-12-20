// Control de la UNO R4 WiFi por Bluetooth LE
// Valor recibido (1 byte): bit 0 = LED naranja, bit 1 = matriz de LED
//   0 = todo apagado, 1 = LED naranja, 2 = matriz, 3 = los dos
// Necesita la librería ArduinoBLE.

#include <ArduinoBLE.h>
#include "Arduino_LED_Matrix.h"

ArduinoLEDMatrix matrix;

BLEService ledService("19B10000-E8F2-537E-4F6C-D104768A1214");
BLEByteCharacteristic ledChar("19B10001-E8F2-537E-4F6C-D104768A1214",
                              BLERead | BLEWrite | BLEWriteWithoutResponse);

const uint32_t MATRIZ_ON[]  = {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF};
const uint32_t MATRIZ_OFF[] = {0, 0, 0};

void aplicar(byte v) {
  digitalWrite(LED_BUILTIN, (v & 1) ? HIGH : LOW);    // bit 0: LED naranja
  matrix.loadFrame((v & 2) ? MATRIZ_ON : MATRIZ_OFF);  // bit 1: matriz
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  matrix.begin();
  if (!BLE.begin()) {
    while (1);   // fallo al iniciar el Bluetooth
  }
  BLE.setDeviceName("R4-LED");
  BLE.setLocalName("R4-LED");
  BLE.setAdvertisedService(ledService);
  ledService.addCharacteristic(ledChar);
  BLE.addService(ledService);
  ledChar.writeValue(0);
  aplicar(0);
  BLE.advertise();
}

void loop() {
  BLEDevice central = BLE.central();
  if (central) {
    while (central.connected()) {
      if (ledChar.written()) {
        aplicar(ledChar.value());
      }
    }
    aplicar(0);        // apaga todo al desconectar
    BLE.advertise();   // vuelve a anunciarse
  }
}
