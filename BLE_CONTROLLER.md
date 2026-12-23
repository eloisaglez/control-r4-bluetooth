# Controlar la placa con la app BLE Controller

Con esta app para el móvil puedes crear tus propios botones y encender los LED sin usar la página web. Sirven los mismos sketches de este repositorio, sin cambiarlos.

Descarga (la app está en inglés):

- **iPhone:** [BLE Controller en la App Store](https://apps.apple.com/es/app/ble-controller-arduino-esp32/id6754522781?l=es-ES). Es la versión probada con estas placas.
- **Android:** [BLE Controller en Google Play](https://play.google.com/store/apps/details?id=com.circuitmagic.iot). Sin probar todavía con estas placas.

## ¿Con qué placas funciona?

| Placa | ¿Sirve? | Sketch |
| --- | --- | --- |
| ESP32 | **Sí, probado** | [`control_esp32/control_esp32.ino`](control_esp32/control_esp32.ino) |
| Arduino UNO R4 WiFi | **Sí, probado** | [`control_r4.ino`](control_r4.ino) |
| Arduino UNO R4 Minima, UNO R3 | No directamente: no tienen Bluetooth. Haría falta un módulo BLE y otro sketch | – |

## 1. Preparar la placa

### Si usas un ESP32

1. Conecta el LED: **GPIO4 → resistencia de 220 Ω → pata larga del LED**, y **pata corta → GND**.
2. En el Gestor de placas del IDE de Arduino, instala **esp32** (de Espressif). No hace falta ninguna librería más.
3. Elige tu placa en *Herramientas → Placa* (si no sabes cuál es, prueba *ESP32 Dev Module*) y selecciona su puerto.
4. Abre `control_esp32/control_esp32.ino` y pulsa **Subir**.

Con **un solo LED** en GPIO4 es suficiente.

El sketch también controla el pin **GPIO2**, por si usas otra placa: muchas ESP32 llevan ahí un LED integrado, que se enciende sin conectar nada. Si la tuya no lo tiene, puedes dejar ese pin libre o conectar un segundo LED igual que el primero.

### Si usas una UNO R4 WiFi

No hay que conectar nada: se usan el LED naranja y la matriz de la placa. Sigue el apartado "Preparar el IDE de Arduino" del [README](README.md) y sube `control_r4.ino`.

## 2. Conectar la app

1. Cierra la página web, nRF Connect y cualquier otra app conectada a la placa: solo admite **una conexión a la vez**.
2. Abre BLE Controller, permite el uso del Bluetooth y busca dispositivos.
3. Elige tu placa:
   - ESP32: **ESP32-LED-xxxx** (las cuatro últimas cifras cambian en cada placa).
   - UNO R4 WiFi: **R4-LED** (a veces sale como "Arduino").

En Android, mira antes en **Settings** que el **modo clásico** esté desactivado: estos sketches usan BLE ([¿qué diferencia hay?](#ble-y-bluetooth-clásico-no-son-lo-mismo)).

## 3. Crear los botones

Estos pasos son de la versión de Android. En iPhone los nombres o el orden pueden variar un poco.

1. Con la placa conectada, entra en **Remote**.
2. Pulsa **Edit** y después **Add button**.
3. Ponle un nombre (por ejemplo, *Encender*), un color y un icono (por ejemplo, una bombilla).
4. En el comando, escribe solo el número, sin espacios ni comillas. Es lo que recibe la placa.
5. Pulsa **Save**.
6. Repite los pasos para el botón de apagar, con el comando `0`.
7. Pulsa **Done** para salir de la edición y prueba los botones.

### Qué comando poner

| Comando | ESP32 | UNO R4 WiFi |
| --- | --- | --- |
| `0` | Todo apagado | Todo apagado |
| `1` | **LED de GPIO4** | LED naranja |
| `2` | LED de GPIO2 (integrado en algunas placas) | Matriz |
| `3` | Los dos LED | LED naranja y matriz |

Para el ESP32 con un solo LED en GPIO4 bastan dos botones:

- **Encender**: comando `1`
- **Apagar**: comando `0`

Cada comando fija el estado de los dos LED. Por ejemplo, `1` enciende el primero y apaga el segundo. Al desconectar la app, la placa lo apaga todo.

Con la página web pasa lo mismo: en el ESP32, el botón que envía `1` controla el LED de GPIO4 y el que envía `2`, el de GPIO2.

## 4. Probar sin botones: el Terminal

En **Terminal** puedes escribir el comando a mano: envía `1` para encender y `0` para apagar. Sirve para saber si el fallo está en un botón mal configurado o en la conexión.

La placa no contesta, así que es normal que no aparezca ningún mensaje de respuesta: fíjate en el LED.

## BLE y Bluetooth clásico: no son lo mismo

Son dos tipos de Bluetooth distintos y **no se entienden entre sí**. Este proyecto usa **solo BLE**.

| | BLE | Bluetooth clásico |
| --- | --- | --- |
| Cómo se conecta | Desde la app o la web, sin emparejar antes | Primero se empareja en los ajustes del móvil |
| Sketch de la placa | Los de este repositorio | Los que usan `BluetoothSerial` |
| Modo en la app BLE Controller | BLE | Clásico (en Android) |
| Página web de este proyecto | Sí | **No** |
| iPhone | Sí | No, con este tipo de placas |
| UNO R4 WiFi | Sí | No |
| ESP32 original | Sí | Sí |

- **El modo de la app tiene que coincidir con el sketch de la placa.** Con los sketches de este repositorio, elige siempre BLE. Si no coinciden, no conectan.
- **El ESP32 original admite los dos tipos**, pero es el sketch el que decide cuál se usa. Con el de este repositorio funciona por BLE.

### ¿Se puede conectar la web a una placa que no sea BLE?

No. La página de este proyecto usa **Web Bluetooth**, que solo funciona con BLE: una placa que solo tenga Bluetooth clásico no aparecerá en la lista.

Para el Bluetooth clásico habría que hacer **otra página** con otra tecnología, [Web Serial](https://developer.chrome.com/blog/serial-over-bluetooth), y poner en la placa un sketch con `BluetoothSerial`. Funciona en Chrome para ordenador y en versiones recientes de Chrome para Android, pero no en iPhone. Con BLE no hace falta nada de esto.

## Qué modelos de ESP32 sirven

Para este proyecto, la placa necesita **BLE**. No importa si además tiene Bluetooth clásico, porque no se usa.

| Modelo | ¿Tiene BLE? | ¿Sirve para este proyecto? |
| --- | --- | --- |
| ESP32 original (WROOM-32, WROOM-32D…) | Sí (y también clásico, que aquí no se usa) | **Sí, probado** |
| ESP32-S3, ESP32-C3, ESP32-C6 | Sí | Debería servir, sin probar |
| ESP32-S2 | No tiene Bluetooth | No |

- **Los pines cambian según la placa.** Mira su esquema y, si hace falta, cambia `PIN_LED1` y `PIN_LED2` al principio del sketch. El LED integrado tampoco está siempre en GPIO2: muchas placas S3, C3 y C6 llevan un LED RGB en otro pin, que este sketch no controla.
- **En el IDE**, elige en *Herramientas → Placa* el modelo que corresponda.

## Si algo no funciona

| Síntoma | Qué hacer |
| --- | --- |
| La placa no aparece | Cierra las demás apps y la web. Después pulsa EN (ESP32) o RESET (UNO R4) y vuelve a buscar. |
| Conecta, pero el LED no se enciende | Con el LED en GPIO4, el comando es `1`. Comprueba que has subido la última versión del sketch y que la pata larga del LED está en el lado de la resistencia. |
| Quieres saber qué le llega al ESP32 | Abre el Monitor Serie a **115200** baudios: por cada botón aparece `Recibido:` y un número. |

En el Monitor Serie puede salir `Recibido: 49` al enviar `1`. Es normal: 49 es el código del carácter "1" cuando se envía como texto. El sketch solo mira los dos últimos bits, que son iguales en el número 1 y en el carácter "1", y por eso funciona con los dos.
