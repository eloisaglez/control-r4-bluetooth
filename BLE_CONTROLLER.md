# Controlar la placa con la app BLE Controller

Con esta app para iPhone puedes crear tus propios botones y encender los LED sin usar la página web. Sirven los mismos sketches de este repositorio, sin cambiarlos.

App: [BLE Controller – Arduino ESP32](https://apps.apple.com/es/app/ble-controller-arduino-esp32/id6754522781?l=es-ES) (gratuita, en inglés).

## ¿Con qué placas funciona?

| Placa | ¿Sirve? | Sketch |
| --- | --- | --- |
| ESP32 | **Sí, probado** con los comandos `2` y `0` | [`control_esp32/control_esp32.ino`](control_esp32/control_esp32.ino) |
| Arduino UNO R4 WiFi | **Debería servir, sin probar todavía** | [`control_r4.ino`](control_r4.ino) |
| Arduino UNO R4 Minima, UNO R3 | No directamente: no tienen Bluetooth. Haría falta un módulo BLE y otro sketch | – |

## 1. Preparar la placa

### Si usas un ESP32

1. Conecta el LED: **GPIO4 → resistencia de 220 Ω → pata larga del LED**, y **pata corta → GND**.
2. En el Gestor de placas del IDE de Arduino, instala **esp32** (de Espressif). No hace falta ninguna librería más.
3. Elige tu placa en *Herramientas → Placa* (si no sabes cuál es, prueba *ESP32 Dev Module*) y selecciona su puerto.
4. Abre `control_esp32/control_esp32.ino` y pulsa **Subir**.

Con **un solo LED** en GPIO4 es suficiente. El sketch admite otro en GPIO2, que es opcional.

### Si usas una UNO R4 WiFi

No hay que conectar nada: se usan el LED naranja y la matriz de la placa. Sigue el apartado "Preparar el IDE de Arduino" del [README](README.md) y sube `control_r4.ino`.

## 2. Conectar la app

1. Cierra la página web, nRF Connect y cualquier otra app conectada a la placa: solo admite **una conexión a la vez**.
2. Abre BLE Controller, permite el uso del Bluetooth y busca dispositivos.
3. Elige tu placa:
   - ESP32: **ESP32-LED-xxxx** (las cuatro últimas cifras cambian en cada placa).
   - UNO R4 WiFi: **R4-LED** (a veces sale como "Arduino").

## 3. Crear los botones

Crea un botón por cada acción, con el nombre que quieras y uno de estos comandos. Escribe solo el número, sin espacios ni comillas.

| Comando | ESP32 | UNO R4 WiFi |
| --- | --- | --- |
| `0` | Todo apagado | Todo apagado |
| `1` | LED de GPIO2 | LED naranja |
| `2` | **LED de GPIO4** | Matriz |
| `3` | Los dos LED | LED naranja y matriz |

Para el ESP32 con un solo LED en GPIO4 bastan dos botones:

- **Encender**: comando `2`
- **Apagar**: comando `0`

Cada comando fija el estado de los dos LED. Por ejemplo, `1` enciende el primero y apaga el segundo. Al desconectar la app, la placa lo apaga todo.

### ¿Por qué se enciende con `2` y no con `1`?

Porque el sketch está pensado para dos LED: `1` es el primero (GPIO2) y `2` es el segundo (GPIO4). Si prefieres encender tu LED con `1`, intercambia los pines al principio de `control_esp32.ino` y vuelve a subirlo, sin mover los cables:

```cpp
const int PIN_LED1 = 4;
const int PIN_LED2 = 2;
```

## Si algo no funciona

| Síntoma | Qué hacer |
| --- | --- |
| La placa no aparece | Cierra las demás apps y la web. Después pulsa EN (ESP32) o RESET (UNO R4) y vuelve a buscar. |
| Conecta, pero el LED no se enciende | Con el LED en GPIO4, el comando es `2`, no `1`. Revisa también que la pata larga esté en el lado de la resistencia. |
| Quieres saber qué le llega al ESP32 | Abre el Monitor Serie a **115200** baudios: por cada botón aparece `Recibido:` y un número. |

En el Monitor Serie puede salir `Recibido: 50` al enviar `2`. Es normal: 50 es el código del carácter "2" cuando se envía como texto. El sketch solo mira los dos últimos bits, que son iguales en el número 2 y en el carácter "2", y por eso funciona con los dos.
