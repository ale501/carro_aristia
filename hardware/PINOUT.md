# 🔌 Pinout y Conexiones — Drybot (Arduino Mega 2560)

Conexión física verificada en el firmware actual ([`Drybot_v7.ino`](../firmware/Drybot_v7/Drybot_v7.ino) y [`Drybot_v8.ino`](../firmware/Drybot_v8/Drybot_v8.ino)).

---

## 1. Controladores de Motor (`4× ZS-X11H`)

El freno (`PARE` / `BRAKE`) en los drivers `ZS-X11H` es **activo en `LOW`** (`PARE_ACTIVO = LOW`).

| Índice | Rueda | Lado | Pin `PWM` | Timer Mega | Pin `DIR (Z/F)` | Pin `PARE (BRAKE)` | Invertido por software |
|---|---|---|---|---|---|---|---|
| `0` | Delantera Izquierda | Izquierdo | `11` | Timer 1 | `30` | `34` | `true` |
| `1` | Trasera Izquierda (AZUL) | Izquierdo | `6` | Timer 4 | `25` | `29` | `true` |
| `2` | Delantera Derecha | Derecho | `2` | Timer 3 | `9` | `26` | `false` |
| `3` | Trasera Derecha | Derecho | `3` | Timer 3 | `10` | `27` | `false` |

> [!IMPORTANT]
> En `Drybot_v7.ino`, el comentario de cabecera antiguo mencionaba los pines `5 / 24 / 28` para la rueda *Delantera Izquierda*, pero el código activo en `motores[4]` ya utiliza **`11 / 30 / 34`**. Al usar el pin `11`, `Drybot_v8.ino` configura también `TCCR1B` (Timer 1) para igualar la frecuencia PWM (~3,9 kHz) de los cuatro motores.

---

## 2. Módulo Bluetooth `HC-05` (`Serial1` — 9600 bps)

| Pin módulo `HC-05` | Conexión en Arduino Mega 2560 | Notas |
|---|---|---|
| `TXD` | Pin `19` (`RX1`) | Conexión directa |
| `RXD` | Pin `18` (`TX1`) | **Usar divisor resistivo `1 kΩ / 2 kΩ`** (5 V → 3,3 V) |
| `STATE` | Pin `40` (`INPUT`) | `HIGH` con dispositivo conectado; al pasar a `LOW`, el firmware activa `paroTotal()` |
| `VCC` | `5V` | Alimentación regulada |
| `GND` | `GND` | Masa común con el Arduino |
| `EN` | Sin conectar | Solo se usa para modo comandos AT |

---

## 3. Otros Periféricos y Pines Reservados

| Componente | Pin Arduino Mega | Uso |
|---|---|---|
| Buzzer (bocina) | `4` (`OUTPUT`) | Señal acústica (comando `A`) |
| LED / Testigo | `A5` (`OUTPUT`) | Luz auxiliar / indicador de estado Bluetooth (en `v8`) |
| USB / Monitor Serie | `0` (`RX0`) y `1` (`TX0`) | **Reservado** para depuración PC (`115200` bps) — no conectar periféricos |

---

## 4. Recomendaciones Eléctricas para Próxima Revisión

1. **Resistencias pull-down (`10 kΩ`) en las líneas `PWM` y `BRAKE`:** aseguran que los drivers no reciban ruido flotante ni giren brevemente mientras el Arduino arranca.
2. **Separación de tierra/potencia:** mantener el cableado de corriente alta de los motores separado de los cables de señal (`Serial1` y `PWM`).
3. **Parada de emergencia física (E-Stop):** interruptor normalmente cerrado (NC) en serie con la alimentación positiva de potencia hacia los 4 drivers `ZS-X11H`.
