# Prueba de motores por BLE

Dos sketches para comprobar que la app **BLE Controller** puede dar órdenes a un motor. Se pueden probar **sin motor**: la placa muestra con sus luces qué está haciendo.

| Placa | Sketch | Estado |
| --- | --- | --- |
| Arduino UNO R4 WiFi | [`prueba_motor_r4/prueba_motor_r4.ino`](prueba_motor_r4/prueba_motor_r4.ino) | Los tres botones funcionan en la placa, sin motor |
| ESP32 | [`prueba_motor/prueba_motor.ino`](prueba_motor/prueba_motor.ino) | Compila; sin probar todavía en la placa |

Ninguno de los dos se ha probado todavía con un motor real. La parada al desconectar solo se ha comprobado en una simulación.

## Cómo probarlo

1. Sube a la placa el sketch que le corresponde.
   - **UNO R4 WiFi:** necesita la librería ArduinoBLE. No hay que conectar nada.
   - **ESP32:** no necesita librerías. Conecta un LED: GPIO4 → resistencia de 220 Ω → pata larga; pata corta → GND.
2. En BLE Controller, conéctate a **R4-MOTOR-xxxx** o **ESP32-MOTOR-xxxx**. El móvil puede seguir mostrando el nombre del sketch anterior.
3. Crea tres botones (los pasos están en la [guía de BLE Controller](../BLE_CONTROLLER.md)):

| Botón | Comando | LED | Matriz (solo R4) |
| --- | --- | --- | --- |
| Avanzar | `A` | Fijo | A |
| Retroceder | `R` | Parpadea | R |
| Parar | `P` | Apagado | P |

El motor sigue en marcha hasta que llega `P`. En el Monitor Serie, a **115200** baudios, aparece cada orden recibida.

## Cuándo para solo

- **Si se desconecta el Bluetooth.** Si la conexión se corta de golpe, por ejemplo al alejarse, la placa puede tardar unos segundos en notarlo.
- **Al cambiar de sentido**, para un momento (0,3 s) antes de girar al revés.
- **En la R4, si el chip de Bluetooth deja de contestar.** La placa para y se reinicia; después hay que volver a conectarse.

## Conectar un motor

El motor **nunca va directo a los pines**: hace falta un driver (L298N, TB6612…) con alimentación aparte y con su GND unido al de la placa.

| Driver | UNO R4 WiFi | ESP32 |
| --- | --- | --- |
| IN1 | pin 5 | GPIO26 |
| IN2 | pin 6 | GPIO27 |
| GND | GND | GND |
