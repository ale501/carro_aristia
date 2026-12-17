# 📖 Manual de Uso y Operación — Robot Drybot

Guía paso a paso para el encendido seguro, vinculación Bluetooth, activación de la batería principal y operación desde el panel de control móvil/tablet.

| Parámetro | Valor |
|---|---|
| **Equipo** | Robot Drybot (prototipo 4WD / orugas) |
| **Dispositivo Bluetooth** | `RC_CONTROLLER_MELIPILLA` |
| **Panel de control** | Panel 2 (app de control de ícono gris oscuro) |

---

## 1. Preparación y Encendido del Sistema de Control

Antes de vincular la tablet o mover el robot, energice primero la placa de control (Arduino) y compruebe que el módulo Bluetooth esté listo:

1. **Verificar la batería principal (azul):** asegúrese de que esté conectada al robot, pero con su interruptor en posición **APAGADO**.
2. **Conectar la alimentación externa al Arduino:** conecte la batería externa (*power bank*) mediante el cable USB hacia la placa Arduino Mega.
3. **Comprobar el LED del módulo Bluetooth:** observe el módulo `HC-05`; debe presentar un **parpadeo rápido continuo**, indicando que está energizado y esperando vinculación.

> [!WARNING]
> **Seguridad previa al enlace:** mantenga siempre el interruptor de la batería principal (azul) en **APAGADO** mientras conecta la alimentación del Arduino y empareja el Bluetooth. Esto evita movimientos inesperados de las orugas durante la puesta en marcha.

---

## 2. Vinculación Bluetooth desde la Tablet

1. Active el **Bluetooth** en la configuración de la tablet.
2. Busque el dispositivo **`RC_CONTROLLER_MELIPILLA`** en la lista de dispositivos vinculados o disponibles.
3. Si aún no está emparejado, selecciónelo e ingrese el PIN configurado en su módulo Bluetooth (por defecto suele ser el asignado al equipo durante el montaje).

---

## 3. Conexión en la Aplicación de Control

1. Abra la aplicación de control (ícono gris oscuro en la barra inferior de la tablet).
2. Presione el botón **`Connect`**.
3. Seleccione **`RC_CONTROLLER_MELIPILLA`** en la lista de dispositivos.
4. Verifique en el robot que la luz roja del módulo Bluetooth cambie a **2 parpadeos cada 3 segundos** (enlace establecido).

### Referencia de LEDs del Módulo Bluetooth (`HC-05`)

| Estado de la luz LED | Significado | Acción recomendada |
|---|---|---|
| **Parpadeo rápido continuo** | Módulo encendido esperando conexión | Vincular y conectar desde la tablet |
| **2 parpadeos cada 3 segundos** | Conexión Bluetooth establecida | Abrir el Panel 2 y encender batería principal |
| **Luz apagada** | Arduino o módulo sin alimentación | Revisar batería externa y cable USB |

---

## 4. Activación de la Batería Principal y Operación (Panel 2)

1. Con el enlace confirmado (2 parpadeos cada 3 s), abra el **Panel 2** dentro de la aplicación (botón rojo en el centro y botones negros alrededor).
2. Encienda ahora el interruptor de la **batería principal (azul)** a posición **ENCENDIDO**.

### Distribución de Controles (Panel 2)

| Zona del panel | Controles | Función en el Drybot | Comando serie |
|---|---|---|---|
| **Lado izquierdo** | 2 botones negros | Oruga/ruedas izquierdas: adelante / atrás | `W` / `S` (al soltar: `w` / `s`) |
| **Lado derecho** | 2 botones negros | Oruga/ruedas derechas: adelante / atrás | `E` / `D` (al soltar: `e` / `d`) |
| **Parte inferior** | 10 botones negros | Selector de velocidad (10 niveles) | `0` .. `9` |
| **Centro del panel** | **1 botón rojo** | **Parada total inmediata** | `X` (o `P`) |

> [!CAUTION]
> **Botón rojo central — Parada de emergencia:** si al soltar un botón una de las orugas continúa girando (por pérdida puntual de trama), presione de inmediato el **botón rojo central** del Panel 2. Si el Bluetooth se desconecta por completo, el pin `STATE` (`40`) detendrá el robot automáticamente.

---

## 5. Lista de Verificación Rápida (Checklist Pre-Operación)

- [ ] Batería principal (azul) conectada con interruptor en **APAGADO**.
- [ ] Alimentación externa conectada a la placa Arduino.
- [ ] Módulo Bluetooth parpadeando rápido antes de conectar.
- [ ] Tablet vinculada a `RC_CONTROLLER_MELIPILLA`.
- [ ] Conexión activa en la app (**2 parpadeos cada 3 s** en el módulo).
- [ ] Panel 2 abierto con el botón rojo visible.
- [ ] Interruptor de batería principal (azul) pasado a **ENCENDIDO**.

---

## 6. Solución Rápida de Inconvenientes

| Inconveniente | Qué hacer |
|---|---|
| El módulo Bluetooth no parpadea | Verifique carga del *power bank* y conexión firme del cable USB al Arduino. |
| No aparece `RC_CONTROLLER_MELIPILLA` | Confirme que el Bluetooth de la tablet esté activo y que el módulo parpadee rápido. |
| El robot no se mueve al presionar botones | Confirme **2 parpadeos cada 3 s** en el Bluetooth y que la batería azul esté en **ENCENDIDO**. |
| Una oruga no se detiene al soltar el botón | Presione de inmediato el **botón rojo central** (`X`) para enviar parada total. |
