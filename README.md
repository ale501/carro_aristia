# 🤖 Drybot / ChickenClean — Carro Robot Avícola (Duoc UC – Ariztía)

Prototipo robótico móvil 4WD / orugas orientado a la **aireación y remoción de cama avícola**, apoyo operativo y futura integración de monitoreo ambiental autónomo en galpones de pollos broiler.

> [!NOTE]
> Este repositorio documenta la plataforma física (**Drybot**) — firmware Arduino, modelos 3D (`.stl`), cableado y manual de operación — y su hoja de ruta hacia navegación autónoma. El ecosistema de monitoreo ambiental con ESP32 + visión artificial + Grafana vive en el repositorio hermano [ariztia-iot-core](https://github.com/ale501/ariztia-iot-core).

---

## 📸 Prototipo Físico y Diseño Mecánico

| Chasis e integración | Oruga y vertedera | Brazo retráctil |
|---|---|---|
| ![Prototipo 01](docs/images/prototipo_01.jpeg) | ![Oruga y vertedera](docs/images/oruga_vertedera_01.jpeg) | ![Brazo retráctil](docs/images/brazo_retractil_01.jpeg) |

---

## 🧭 Estado del Proyecto: Implementado vs. Arquitectura Objetivo

| Capa | Estado Actual (**v1 — Teleoperado**) | Arquitectura Objetivo (**v2 — Autónomo / Industrial**) |
|---|---|---|
| **Controlador** | Arduino Mega 2560 | Migración a **ESP32 (WiFi 2.4 GHz)** / híbrido (ESP32 + Mega o RPi) |
| **Locomoción** | 4× motores con drivers `ZS-X11H` (tracción diferencial tipo tanque) | 4WD con encoders, rampa suave y control autónomo de rutas |
| **Comunicación** | Bluetooth clásico `HC-05` (`Serial1`, 9600 bps) + app móvil/tablet | **WiFi 2.4 GHz** (HTTP / MQTT / WebSocket) conectado a `ariztia-iot-core` |
| **Operación** | Teleoperación manual por tablet/PC | **Automatización autónoma** (rutinas programadas, evasión y sensores) + respaldo manual |
| **Implementos** | Chasis modular (`dryblox`), orugas, vertedera frontal y brazo retráctil | Rodillo/vertedera motorizada + dispensador y sensores ambientales |
| **Seguridad** | Freno por pérdida de enlace (`STATE` en pin 40) + paro `X`/`P` | Parada de emergencia física (E-Stop), watchdog hardware y gabinete IP65+ |

<details>
<summary>Ver diagrama de subsistemas objetivo (<code>docs/ARQUITECTURA.svg</code>)</summary>

![Arquitectura del robot avícola](docs/ARQUITECTURA.svg)

</details>

---

## 📂 Estructura del Repositorio

```text
carro_aristia/
├── README.md
├── firmware/
│   ├── Drybot_v8/Drybot_v8.ino     # Versión mejorada (no bloqueante, rampa suave, calibración, Timer 1+3+4, watchdog)
│   ├── Drybot_v7/Drybot_v7.ino     # Versión base de operación en terreno (control tanque Bluetooth)
│   ├── test_secuencia/             # carro_4_ruedas.ino (prueba autónoma de avance y giro)
│   └── legacy/                     # Versiones anteriores (Drybot_v4, v5, v6)
├── hardware/
│   ├── PINOUT.md                   # Mapa completo de conexiones (Arduino Mega + ZS-X11H + HC-05)
│   └── stl/
│       ├── chasis/                 # Chasis completo, piezas 01–04 y versión dividida en 6 partes
│       ├── dryblox/                # Estructura modular (frente, atrás, lados, techo)
│       ├── ruedas_engranajes/      # Rueda engranaje completa y prueba plana
│       ├── vertedera/              # Arado/vertedera frontal (⚠️ imprimir a escala 300%)
│       └── brazo_retractil/        # Brazo interno y tubo hueco de 10 orificios
└── docs/
    ├── MANUAL_DE_USO.md            # Guía paso a paso de encendido seguro, vinculación y operación
    ├── ESPECIFICACIONES.md         # Contexto del galpón, arquitectura objetivo y análisis técnico
    ├── ARQUITECTURA.svg            # Diagrama vectorial de subsistemas
    └── images/                     # Fotografías del prototipo y renders
```

---

## 🔌 Resumen de Hardware y Control

* **Placa principal:** Arduino Mega 2560
* **Drivers de motor:** 4× `ZS-X11H` (control independiente de `PWM`, `DIR` y `BRAKE` activo en `LOW`)
* **Comunicación:** Módulo Bluetooth `HC-05` conectado en `Serial1` (pin `19 RX1` / pin `18 TX1` con divisor resistivo `1 kΩ / 2 kΩ` y pin `STATE` en `40`)
* **Periféricos:** Buzzer en pin `4`, LED testigo en pin `A5`

👉 El detalle completo de pines y esquema eléctrico está en [`hardware/PINOUT.md`](hardware/PINOUT.md).

### Protocolo de Comandos (Bluetooth / Monitor Serie)

El robot se conduce como un **tanque de orugas** (cada lado responde a su propio par de botones):

| Comando | Acción al presionar | Comando al soltar | Lado |
|---|---|---|---|
| `W` | Lado izquierdo adelante | `w` | Izquierdo |
| `S` | Lado izquierdo atrás | `s` | Izquierdo |
| `E` | Lado derecho adelante | `e` | Derecho |
| `D` | Lado derecho atrás | `d` | Derecho |
| `X` / `P` | **Paro total de emergencia** (suelta botones y activa frenos) | `x` (sin efecto) | Ambos |
| `A` | Bocina (buzzer) | — | — |
| `0` .. `9` | Nivel de velocidad (`VEL_MIN` 60 a `VEL_MAX` 255) | — | Ambos |

* `W + E`: avanza recto | `S + D`: retrocede recto | `W + D`: gira a la derecha sobre su eje | `S + E`: gira a la izquierda sobre su eje.

---

## 🖨️ Piezas 3D (`.stl`) y Notas de Impresión

Todas las piezas listas para laminar están en [`hardware/stl/`](hardware/stl):

* **Chasis (`chasis/`):** versión completa (`Drybot_chassis_completo.stl`) o segmentada en 4 y 6 piezas para impresoras de cama estándar.
* **Modular (`dryblox/`):** paneles frontal, trasero, laterales (x2) y techo.
* **Tracción (`ruedas_engranajes/`):** rueda engranaje completa y prueba plana.
* **Vertedera (`vertedera/`):** ⚠️ **imprimir a escala 300%** respecto al archivo original (`Plow-*.stl`).
* **Brazo retráctil (`brazo_retractil/`):** `brazo_interno_33x25_10_orificios_cabezal.stl` y `tubo_hueco_2mm_10_orificios_cabezal.stl`.
* **Material recomendado:** **PETG** o **ABS** (mayor resistencia mecánica y térmica que PLA en galpones con humedad y temperatura elevada).

---

## 📖 Documentación Relacionada

* **[Manual de Uso y Operación](docs/MANUAL_DE_USO.md):** secuencia obligatoria de encendido, códigos LED del Bluetooth y solución de problemas.
* **[Especificaciones y Revisión Técnica](docs/ESPECIFICACIONES.md):** parámetros del galpón avícola, requisitos de bioseguridad y criterios de ingeniería para pasar de prototipo a entorno industrial.
* **[Pinout de Hardware](hardware/PINOUT.md):** tabla de pines, timers PWM y recomendaciones eléctricas.

---

## 🛠️ Roadmap de Mejoras y Próxima Evolución (ESP32 + Automatización)

1. **Firmware actual (`Drybot_v8.ino`):**
   * Unificar la frecuencia PWM en el **Timer 1** (pin `11`) además de Timers 3 y 4.
   * Reemplazar `delay()` bloqueantes (cambio de sentido y bocina) por temporizadores no bloqueantes con `millis()`.
   * Reincorporar rampa suave de aceleración y factor de calibración individual por rueda (`ajuste[4]`).
   * Añadir timeout de seguridad / watchdog AVR (`<avr/wdt.h>`) y uso visual de `ledPin` (`A5`).
2. **Migración a ESP32 con WiFi 2.4 GHz (próxima etapa):**
   * Instalar un **ESP32** para reemplazar o puentear el `HC-05` y habilitar conectividad **WiFi 2.4 GHz** (mejor alcance y penetración en galpones que Bluetooth clásico o 5 GHz).
   * Permitir comunicación bidireccional (comandos remotos + telemetría de estado/batería/sensores) integrada con el ecosistema [`ariztia-iot-core`](https://github.com/ale501/ariztia-iot-core).
   * **Automatización del robot:** incorporar sensores de evasión de obstáculos (ultrasónicos/ToF + bumper), encoders/odometría y una máquina de estados autónoma (`PATRULLA`, `EVASION`, `MANUAL`, `EMERGENCIA`) para que opere solo en rutas definidas sin depender de manejo manual constante.
3. **Hardware y Seguridad:**
   * Sustituir la doble alimentación manual (*power bank* + batería principal) por un regulador **DC-DC 12V→5V** con **resistencias pull-down** en `PWM`/`BRAKE` para arranque seguro.
   * Incorporar **E-Stop físico** en la línea de potencia, gabinete sellado (**IP54/IP65+**) y baterías **LiFePO4** para operación prolongada en cama húmeda.
