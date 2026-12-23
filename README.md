# Control de Arduino UNO R4 WiFi por Bluetooth

Proyecto de aula: controlar desde el móvil el LED naranja y la matriz de LED de una **Arduino UNO R4 WiFi** mediante Bluetooth LE (BLE), sin cables.

> **Importante: este proyecto usa solo BLE, no Bluetooth clásico.**
>
> - **Página web:** solo se conecta con placas que tengan BLE.
> - **iPhone:** con este tipo de placas solo funciona BLE.
>
> Más información en [BLE y Bluetooth clásico: no son lo mismo](BLE_CONTROLLER.md#ble-y-bluetooth-clásico-no-son-lo-mismo).

## Contenido del repositorio

| Archivo | Para qué sirve |
| --- | --- |
| `index.html` | Página web con botones de iconos que se conecta a la placa (Web Bluetooth). Es la que publica GitHub Pages. |
| `control_r4/control_r4.ino` | Programa (sketch) que se sube a la placa. |
| `control_esp32/control_esp32.ino` | El mismo control para una placa ESP32. |
| `motores/` | Sketches para probar órdenes de motor (avanzar, retroceder, parar) en la R4 y en el ESP32, con su [guía](motores/README.md). |
| `BLE_CONTROLLER.md` | Guía para usar la app BLE Controller en lugar de la web. |
| `README.md` | Esta explicación. |

## Material

- Arduino UNO R4 WiFi (el Bluetooth viene integrado; la UNO R4 Minima no lo tiene).
- Cable USB-C **de datos** (muchos cables solo cargan).
- Ordenador con Arduino IDE 2.x.
- Móvil Android o iPhone. En iPhone hace falta el navegador gratuito **Bluefy**; en Android basta Chrome.
- App gratuita **nRF Connect**, para comprobar la placa antes de usar la web.

## Cómo funciona

La placa ofrece un **servicio** BLE con una **característica**: un "cajón" donde el móvil deja un número de 1 byte. Cada pieza se identifica con un UUID.

| Pieza | UUID |
| --- | --- |
| Servicio | `19B10000-E8F2-537E-4F6C-D104768A1214` |
| Característica | `19B10001-E8F2-537E-4F6C-D104768A1214` |

Los UUID valen cualquiera, pero deben ser **iguales en la placa y en la página**. El valor enviado se interpreta por bits:

| Valor | LED naranja | Matriz |
| --- | --- | --- |
| 0 | apagado | apagada |
| 1 | encendido | apagada |
| 2 | apagado | encendida |
| 3 | encendido | encendida |

BLE admite **una sola conexión a la vez**: si otra app está conectada a la placa, el resto no la ve.

## 1. Preparar el IDE de Arduino

1. En el Gestor de placas, instala **Arduino UNO R4 Boards**.
2. Selecciona *Arduino UNO R4 WiFi* en *Herramientas → Placa*.
3. Selecciona el puerto de la placa (un COM distinto de COM1).
4. Instala la librería **ArduinoBLE** (*Programa → Incluir librería → Gestionar bibliotecas*).
5. Abre `control_r4/control_r4.ino` y pulsa **Subir**.

## 2. Probar la placa con nRF Connect

1. Abre nRF Connect y escanea. Busca **R4-LED** (a veces sale como "Arduino"). El número que aparece al lado es la intensidad de la señal, no parte del nombre.
2. Pulsa **Connect** (en iPhone, abre la pestaña **Services**).
3. Despliega el servicio `19B10000-…`, localiza `19B10001-…` y pulsa la flecha de escribir.
4. Elige el formato **Byte array**, escribe `01` y envía: debe encenderse el LED naranja. Prueba `02`, `03` y `00`.
5. Pulsa **Disconnect** al terminar.

## 3. Controlarla con la página web

Web Bluetooth solo funciona en páginas `https://`. Con GitHub Pages (*Settings → Pages*, rama `main`, carpeta raíz) la página queda en `https://<usuario>.github.io/<repositorio>`.

1. En iPhone, abre esa dirección en **Bluefy**. En Android, en **Chrome**.
2. Con la placa alimentada y sin otra app conectada, pulsa **Conectar** y elige la placa.
3. Cuando ponga "Conectado", toca los botones. El último que has enviado queda marcado con un borde.
4. Para añadir, cambiar o borrar botones, pulsa **Editar botones**. Puedes elegir nombre, icono, color, posición y comando. Se guardan solo en ese navegador.
5. El comando es un número del 0 al 3 (LED) o una letra de la A a la Z (por ejemplo, para motores: `A` avanzar, `R` retroceder, `P` parar). La letra se envía como 1 byte con su código ASCII. **Los sketches de los LED no entienden las letras**: hace falta un sketch que las use.
6. Con **Funciona solo mientras lo mantengo pulsado**, el botón envía su comando al pulsarlo y otro al soltarlo, por ejemplo `P` para parar.

## 4. Controlarla con la app BLE Controller

También puedes crear tus propios botones con la app BLE Controller. La [guía de BLE Controller](BLE_CONTROLLER.md) explica paso a paso cómo conectar la app y crear los botones, e incluye las conexiones del ESP32.

## Compatibilidad

| Opción | Android | iPhone |
| --- | --- | --- |
| nRF Connect | Sí | Sí |
| Página web (Web Bluetooth) | Chrome | Bluefy (Safari no lo admite) |
| App BLE Controller ([guía](BLE_CONTROLLER.md)) | Existe, sin probar | Sí |

Probado: iPhone con nRF Connect, con la página web en Bluefy y con la app BLE Controller. Sin probar en este proyecto: Android.

## Problemas frecuentes

| Síntoma | Solución |
| --- | --- |
| El IDE dice "No device found on COM1" | Puerto equivocado o cable que solo carga: cambia de cable y de puerto USB y elige un COM distinto de COM1. |
| La placa no aparece en *Puerto* | Doble pulsación rápida de RESET (el LED late) y mira si sale un puerto nuevo. |
| La placa no sale en el escaneo o se queda en "Connecting" | Pulsa RESET; si no basta, desenchufa y vuelve a enchufar el USB. Cierra las apps que la usen. |
| Los botones no encienden nada | En nRF Connect, escribe con formato **Byte array** (`01`), no como texto. |

## Ampliaciones

- **Motores:** nunca desde un pin directamente; usa un driver (L298N, TB6612…) con alimentación externa y GND común.
- **Sensores:** añade una característica con `BLENotify` y recíbela en la página con `startNotifications()`.
- En el bucle de conexión evita `delay()` largos, o el Bluetooth dejará de responder.
