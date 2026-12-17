# 📐 Especificaciones Técnicas y Revisión de Ingeniería

Resumen consolidado de los documentos técnicos del proyecto (**ChickenClean / Drybot**, Duoc UC – Ariztía) para guiar la evolución del prototipo actual hacia una versión autónoma e industrializable.

---

## 1. Contexto Operativo del Galpón (Pollos Broiler, 0–45 días)

| Parámetro del galpón | Valor típico | Impacto en el diseño del robot |
|---|---|---|
| **Dimensiones** | `100–200 m` largo × `12–15 m` ancho | Autonomía de batería y patrón de cobertura |
| **Columnas estructurales** | Cada `3–5 m` en ambos sentidos | Evasión de obstáculos y navegación |
| **Superficie y cama** | Tierra compactada + viruta/cascarilla (`8–15 cm`) | Tracción tipo oruga / ruedas anchas y altura libre (`8–12 cm`) |
| **Obstáculos internos** | Líneas de bebederos *nipple* y comederos tolva/plato | Altura máxima reducida y detección frontal |
| **Temperatura / Humedad** | `32 °C` (día 1) → `21 °C` (día 45) / `50–70 % HR` | Gestión térmica y protección contra corrosión |
| **Ambiente y densidad** | Polvo orgánico, amoníaco ($NH_3$), `12–18 aves/m²` | Protección IP, baja emisión acústica y velocidad segura |

---

## 2. Prototipo Actual vs. Arquitectura Objetivo

### 2.1 Prototipo Funcional Actual (v1)
* **Controlador:** Arduino Mega 2560.
* **Potencia:** 4× drivers `ZS-X11H` (tracción diferencial tipo tanque).
* **Teleoperación:** Bluetooth `HC-05` (`Serial1`, 9600 bps) con detección de desconexión vía pin `STATE`.
* **Chasis e implementos:** piezas impresas en 3D (`dryblox`, chasis segmentado, vertedera frontal y brazo retráctil).

### 2.2 Próxima Mejora Planificada: Integración ESP32 (WiFi 2.4 GHz) y Automatización

Como evolución directa del prototipo v1, se planifica incorporar un módulo **ESP32** para dotar al robot de conectividad **WiFi 2.4 GHz** y capacidad de **operación autónoma**:

* **Conectividad 2.4 GHz:** reemplaza la limitación de alcance del Bluetooth clásico (`HC-05`) por WiFi 2.4 GHz (mayor alcance y penetración entre estructuras metálicas del galpón), habilitando comunicación continua vía HTTP/MQTT/WebSockets con el servidor de monitoreo (`ariztia-iot-core`).
* **Automatización de recorridos:** transición desde control manual por tablet hacia rutinas autónomas basadas en sensores de distancia/obstáculos, encoders de rueda y máquina de estados (`PATRULLA_AUTONOMA`, `EVASION`, `TELEOPERADO`, `PARO_EMERGENCIA`), manteniendo prioridad absoluta del paro manual y fail-safe local ante pérdida de señal WiFi.
* **Arquitectura de transición recomendada:**
  1. *Fase intermedia (ESP32 puente):* conectar el ESP32 por UART (`Serial1`, con adaptador de nivel 5 V ↔ 3,3 V) al Arduino Mega para mantener el cableado actual de los 4 `ZS-X11H`.
  2. *Fase integrada (ESP32 principal):* migrar el control completo al ESP32 verificando compatibilidad lógica de `3,3 V` con los drivers `ZS-X11H` y evitando pines *strapping* o solo-entrada del ESP32 para señales de motor.

### 2.3 Arquitectura Híbrida Propuesta para Fase Autónoma Avanzada (v2+)
Definida en los informes técnicos de diseño del proyecto:

| Subsistema | Componente de diseño preliminar | Propósito |
|---|---|---|
| **Cómputo alto nivel** | Raspberry Pi 5 (8 GB RAM) | Navegación autónoma (ROS 2 + SLAM) y comunicaciones |
| **Control tiempo real** | STM32 Nucleo F446RE (o Arduino Opta / Mega dedicado) | Lazo cerrado de motores, odometría y seguridad |
| **Navegación** | LiDAR 2D (`RPLidar A1M8`) + IMU (`BNO055` 9-DOF) + encoders | Mapeo del galpón y evasión de columnas/aves |
| **Sensores ambientales** | `SHT31` (Temp/HR, I2C), `SCD41` ($CO_2$ NDIR), sensores $NH_3$ | Calidad ambiental en cama y monitoreo en tiempo real |
| **Energía** | Batería `LiFePO4 12V 10–20Ah` + reguladores DC/DC (`12V→5V`) | Mayor seguridad térmica que LiPo y 4–8 h de autonomía |
| **Seguridad física** | Botón **E-Stop** industrial (NC, 22 mm) | Corte físico inmediato de potencia |

---

## 3. Hallazgos de Inviabilidad Industrial y Requisitos para Producción

Según el informe de evaluación eléctrica y de automatización industrial del proyecto, antes de operar de forma continua y autónoma en un galpón real sin supervisión directa se deben resolver los siguientes puntos:

1. **Robustez ambiental (IEC 60529):** electrónica de consumo (Arduino/RPi) y sensores ópticos/químicos expuestos sufren corrosión por $NH_3$, humedad y polvo orgánico. Se requiere gabinete sellado (**IP65/IP66**) y sensores encapsulados (IP67).
2. **Seguridad funcional (ISO 12100 / ISO 13849-1 / IEC 60204-1):**
   * Incorporar **separación potencia/control**, aislamiento galvánico en drivers y filtrado EMI/EMC (IEC 61000).
   * Agregar **relé de seguridad** y **watchdog independiente** (no depender solo de software Linux/ROS 2 para frenado de emergencia).
3. **Bienestar animal (Ley 20.380 / guías EFSA):**
   * Limitar ruido y velocidad para evitar estrés en las aves.
   * Evitar riesgo de atrapamiento en orugas/vertedera y proteger eléctricamente la operación sobre cama húmeda.
4. **Confiabilidad de comunicaciones:** el WiFi puede atenuarse en galpones con estructuras metálicas; conviene buffering local y reconexión automática o enlace redundante.
