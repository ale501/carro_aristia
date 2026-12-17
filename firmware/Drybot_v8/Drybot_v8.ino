/* =============================================================================
   CARRO ROBOT 4 RUEDAS (DRYBOT v8) — Control tipo TANQUE DE ORUGAS
   Arduino Mega 2560 + 4 drivers ZS-X11H + Bluetooth HC-05 en Serial1 (19/18)
   =============================================================================

   MEJORAS EN v8 RESPECTO A v7:
     1. Sincronización real de pines y configuración de Timer 1 (pin 11),
        Timer 3 (pines 2, 3) y Timer 4 (pin 6) a ~3,9 kHz.
     2. Rampa de aceleración suave no bloqueante (millis) + pausa segura al
        invertir sentido sin congelar loop().
     3. Bocina no bloqueante: nunca retrasa un comando de paro (X / P).
     4. Calibración individual por rueda (ajuste[4]) para compensar desgaste
        o diferencias entre motores.
     5. Watchdog hardware AVR (WDTO_1S) + indicador visual en ledPin (A5).

   CÓMO SE MANEJA (Panel 2 — control por flancos apretar / soltar):
     Botón              Al apretar   Al soltar   Lado
     -----------------  ----------   ---------   ---------
     Izquierdo adelante     W            w       izquierdo
     Izquierdo atrás        S            s       izquierdo
     Derecho adelante       E            e       derecho
     Derecho atrás          D            d       derecho
     Detener todo           X / P        x       ambos (paro inmediato)
     Bocina                 A            -       -
     Velocidad              0..9         -       ambos (60..255)

   === PINES VERIFICADOS (Arduino Mega 2560) ===
   Rueda                     PWM   DIR(Z/F)  PARE(BRAKE)  Invertido  Timer
   Delantera Izquierda       11      30         34          sí       Timer 1
   Trasera Izquierda AZUL     6      25         29          sí       Timer 4
   Delantera Derecha          2       9         26          no       Timer 3
   Trasera Derecha            3      10         27          no       Timer 3

   BLUETOOTH HC-05 (Serial1, 9600 baudios):
     TXD -> pin 19 (RX1)
     RXD <- pin 18 (TX1) con divisor resistivo 1 kΩ / 2 kΩ
     STATE -> pin 40 | VCC -> 5V | GND -> GND

   OTROS:
     Buzzer -> pin 4 | LED estado -> pin A5 | Pines 0 y 1 reservados (USB)
   ============================================================================= */

#include <avr/wdt.h>

#define Consola Serial1

const uint8_t PIN_BUZZER   = 4;
const uint8_t PIN_LED      = A5;
const int     PIN_BT_STATE = 40; // HIGH = Bluetooth conectado (-1 = deshabilitado)

struct Motor {
  uint8_t     pinPWM;
  uint8_t     pinDIR;
  uint8_t     pinPARE;
  bool        invertido;
  const char *nombre;
};

// Motores ordenados por lado: [0,1] = IZQUIERDA | [2,3] = DERECHA
const Motor motores[4] = {
  // PWM  DIR  PARE  invertido  nombre
  { 11,   30,  34,  true,  "Delantera Izquierda" },
  {  6,   25,  29,  true,  "Trasera Izquierda AZUL" },
  {  2,    9,  26,  false, "Delantera Derecha" },
  {  3,   10,  27,  false, "Trasera Derecha" }
};

// Factor de calibración por rueda (0.0 a 1.0). Ajustar si el carro se desvía.
const float ajuste[4] = { 1.00f, 1.00f, 1.00f, 1.00f };

const uint8_t PARE_ACTIVO = LOW; // En el ZS-X11H el freno se activa en LOW

// --- Velocidad y rampa suave -------------------------------------------------
int valSpeed = 180;
const int VEL_MIN    = 60;
const int VEL_MAX    = 255;
const int PWM_MINIMO = 30;

const unsigned long PAUSA_CAMBIO_SENTIDO_MS = 150;
const unsigned long RAMPA_INTERVALO_MS      = 15;
const int           RAMPA_PASO              = 15;

// Opcional: si la app envía heartbeat periódico, definir > 0 (ej. 1500 ms).
// Mantener en 0 cuando la app solo envía caracteres al apretar y soltar.
const unsigned long TIMEOUT_COMANDO_MS = 0;

// --- Estado de botones y cinemática por lado ---------------------------------
bool izqAdelante = false;
bool izqAtras    = false;
bool derAdelante = false;
bool derAtras    = false;

struct EstadoLado {
  int           actual;
  int           objetivo;
  unsigned long pausaHastaMs;
};

EstadoLado ladoIzq = { 0, 0, 0 };
EstadoLado ladoDer = { 0, 0, 0 };

unsigned long ultimaActualizacionRampaMs = 0;
unsigned long ultimoComandoMs            = 0;

// --- Estado no bloqueante de bocina y LED ------------------------------------
uint8_t       bocinaPaso       = 0;
unsigned long bocinaProximoMs  = 0;
unsigned long ledUltimoCambioMs = 0;
bool          ledEstado        = false;

/* =============================================================================
   CONTROL DE MOTORES (CAPA BAJA)
   ============================================================================= */

void pareMotor(uint8_t i, bool frenar) {
  uint8_t libre = (PARE_ACTIVO == HIGH) ? LOW : HIGH;
  digitalWrite(motores[i].pinPARE, frenar ? PARE_ACTIVO : libre);
}

void pareActivar() {
  for (uint8_t i = 0; i < 4; i++) {
    analogWrite(motores[i].pinPWM, 0);
    pareMotor(i, true);
  }
}

void aplicarMotor(uint8_t i, int v) {
  const Motor &m = motores[i];

  if (v == 0) {
    analogWrite(m.pinPWM, 0);
    pareMotor(i, true);
    return;
  }

  bool adelante = (v > 0);
  if (m.invertido) adelante = !adelante;
  digitalWrite(m.pinDIR, adelante ? HIGH : LOW);

  int pwm = (int)(abs(v) * ajuste[i] + 0.5f);
  pwm = constrain(pwm, PWM_MINIMO, 255);
  pareMotor(i, false);
  analogWrite(m.pinPWM, pwm);
}

void aplicarLado(bool izquierdo, int v) {
  if (izquierdo) {
    aplicarMotor(0, v);
    aplicarMotor(1, v);
  } else {
    aplicarMotor(2, v);
    aplicarMotor(3, v);
  }
}

bool cambiaSentido(int actual, int nuevo) {
  return (actual > 0 && nuevo < 0) || (actual < 0 && nuevo > 0);
}

int calcularLado(bool adelante, bool atras) {
  if (adelante && !atras) return  valSpeed;
  if (atras && !adelante) return -valSpeed;
  return 0;
}

void actualizarObjetivos() {
  ladoIzq.objetivo = calcularLado(izqAdelante, izqAtras);
  ladoDer.objetivo = calcularLado(derAdelante, derAtras);
}

void pasoRampaLado(bool izquierdo, EstadoLado &lado, unsigned long ahora) {
  if (lado.actual == lado.objetivo) return;

  // Paro inmediato cuando el objetivo es 0 (prioridad de seguridad)
  if (lado.objetivo == 0) {
    lado.actual = 0;
    lado.pausaHastaMs = 0;
    aplicarLado(izquierdo, 0);
    return;
  }

  // Si invierte sentido, primero frenar y esperar sin bloquear loop()
  if (cambiaSentido(lado.actual, lado.objetivo)) {
    lado.actual = 0;
    aplicarLado(izquierdo, 0);
    lado.pausaHastaMs = ahora + PAUSA_CAMBIO_SENTIDO_MS;
    return;
  }

  if (lado.pausaHastaMs > 0 && (long)(ahora - lado.pausaHastaMs) < 0) {
    return;
  }
  lado.pausaHastaMs = 0;

  // Arrancar desde PWM_MINIMO para evitar zona muerta del driver
  if (lado.actual == 0) {
    lado.actual = (lado.objetivo > 0) ? min(PWM_MINIMO, lado.objetivo)
                                      : max(-PWM_MINIMO, lado.objetivo);
  } else if (lado.actual < lado.objetivo) {
    lado.actual = min(lado.actual + RAMPA_PASO, lado.objetivo);
  } else {
    lado.actual = max(lado.actual - RAMPA_PASO, lado.objetivo);
  }

  aplicarLado(izquierdo, lado.actual);
}

void actualizarRampa(unsigned long ahora) {
  if ((ahora - ultimaActualizacionRampaMs) < RAMPA_INTERVALO_MS) return;
  ultimaActualizacionRampaMs = ahora;

  pasoRampaLado(true,  ladoIzq, ahora);
  pasoRampaLado(false, ladoDer, ahora);
}

// Paro total inmediato: limpia botones, objetivos y activa frenos en hardware.
void paroTotal() {
  izqAdelante = izqAtras = derAdelante = derAtras = false;
  ladoIzq = { 0, 0, 0 };
  ladoDer = { 0, 0, 0 };
  pareActivar();
}

/* =============================================================================
   BOCINA Y LED DE ESTADO (NO BLOQUEANTES)
   ============================================================================= */

void iniciarBocina(unsigned long ahora) {
  bocinaPaso = 1;
  digitalWrite(PIN_BUZZER, HIGH);
  bocinaProximoMs = ahora + 150;
}

void actualizarBocina(unsigned long ahora) {
  if (bocinaPaso == 0 || (long)(ahora - bocinaProximoMs) < 0) return;

  switch (bocinaPaso) {
    case 1:
      digitalWrite(PIN_BUZZER, LOW);
      bocinaPaso = 2;
      bocinaProximoMs = ahora + 80;
      break;
    case 2:
      digitalWrite(PIN_BUZZER, HIGH);
      bocinaPaso = 3;
      bocinaProximoMs = ahora + 200;
      break;
    default:
      digitalWrite(PIN_BUZZER, LOW);
      bocinaPaso = 0;
      break;
  }
}

void actualizarLedEstado(unsigned long ahora, bool btConectado) {
  if (PIN_BT_STATE < 0) return;

  if (btConectado) {
    digitalWrite(PIN_LED, HIGH);
    return;
  }

  if ((ahora - ledUltimoCambioMs) >= 400) {
    ledUltimoCambioMs = ahora;
    ledEstado = !ledEstado;
    digitalWrite(PIN_LED, ledEstado ? HIGH : LOW);
  }
}

/* =============================================================================
   PROCESADOR DE COMANDOS
   ============================================================================= */

void executeCommand(char command) {
  unsigned long ahora = millis();

  switch (command) {
    case 'W': izqAdelante = true;  break;
    case 'w': izqAdelante = false; break;
    case 'S': izqAtras    = true;  break;
    case 's': izqAtras    = false; break;

    case 'E': derAdelante = true;  break;
    case 'e': derAdelante = false; break;
    case 'D': derAtras    = true;  break;
    case 'd': derAtras    = false; break;

    case 'X':
    case 'P':
      paroTotal();
      Serial.println(F("PARO TOTAL"));
      return;
    case 'x':
      return;

    case 'A':
      iniciarBocina(ahora);
      return;

    case '0': case '1': case '2': case '3': case '4':
    case '5': case '6': case '7': case '8': case '9':
      valSpeed = map(command - '0', 0, 9, VEL_MIN, VEL_MAX);
      break;

    default:
      return;
  }

  ultimoComandoMs = ahora;
  actualizarObjetivos();

  Serial.print(F("Cmd ")); Serial.print(command);
  Serial.print(F(" -> obj izq: ")); Serial.print(ladoIzq.objetivo);
  Serial.print(F(" der: "));       Serial.println(ladoDer.objetivo);
}

/* =============================================================================
   SETUP Y LOOP
   ============================================================================= */

void setup() {
  wdt_disable();

  Serial.begin(115200);
  Consola.begin(9600);

  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(PIN_LED, LOW);

  for (uint8_t i = 0; i < 4; i++) {
    pinMode(motores[i].pinPARE, OUTPUT);
    pinMode(motores[i].pinPWM, OUTPUT);
    pinMode(motores[i].pinDIR, OUTPUT);
    analogWrite(motores[i].pinPWM, 0);
  }
  pareActivar();

  if (PIN_BT_STATE >= 0) pinMode(PIN_BT_STATE, INPUT);

  // Frecuencia PWM ~3,9 kHz para los 4 drivers ZS-X11H:
  //   Timer 1 -> pin 11 (Delantera Izquierda)
  //   Timer 3 -> pines 2, 3 (Derecha)
  //   Timer 4 -> pin 6 (Trasera Izquierda)
  TCCR1B = (TCCR1B & 0b11111000) | 0x02;
  TCCR3B = (TCCR3B & 0b11111000) | 0x02;
  TCCR4B = (TCCR4B & 0b11111000) | 0x02;

  wdt_enable(WDTO_1S);
  Serial.println(F("Drybot v8 listo: W/S izq, E/D der, X/P paro."));
}

void loop() {
  wdt_reset();
  unsigned long ahora = millis();

  while (Consola.available() > 0) {
    executeCommand((char)Consola.read());
  }

  while (Serial.available() > 0) {
    executeCommand((char)Serial.read());
  }

  bool btConectado = (PIN_BT_STATE < 0) || (digitalRead(PIN_BT_STATE) == HIGH);

  if (!btConectado && (ladoIzq.actual != 0 || ladoDer.actual != 0 ||
                       ladoIzq.objetivo != 0 || ladoDer.objetivo != 0)) {
    paroTotal();
    Serial.println(F("Bluetooth desconectado: carro detenido."));
  }

  if (TIMEOUT_COMANDO_MS > 0 &&
      (ladoIzq.actual != 0 || ladoDer.actual != 0) &&
      (ahora - ultimoComandoMs) > TIMEOUT_COMANDO_MS) {
    paroTotal();
    Serial.println(F("Timeout de comando: carro detenido."));
  }

  actualizarRampa(ahora);
  actualizarBocina(ahora);
  actualizarLedEstado(ahora, btConectado);
}
