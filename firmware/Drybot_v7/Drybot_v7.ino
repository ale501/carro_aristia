/* =============================================================================
   CARRO ROBOT 4 RUEDAS — Control tipo TANQUE DE ORUGAS
   Arduino Mega 2560 + 4 drivers ZS-X11H + Bluetooth en Serial1 (19 RX, 18 TX)
   =============================================================================

   CÓMO SE MANEJA (como un tanque: cada lado tiene su propio control)

     Botón              Al apretar   Al soltar   Lado
     -----------------  ----------   ---------   ---------
     Izquierdo adelante     W            w       izquierdo
     Izquierdo atrás        S            s       izquierdo
     Derecho adelante       E            e       derecho
     Derecho atrás          D            d       derecho
     Detener todo           X            x       ambos (paro total)

   Combinaciones:
     W + E  -> avanza recto            S + D  -> retrocede recto
     W + D  -> gira a la DERECHA       S + E  -> gira a la IZQUIERDA
               en el lugar                       en el lugar
     solo W -> curva hacia la derecha (pivota sobre el lado derecho)
     solo E -> curva hacia la izquierda

   Extras (opcionales, si tu app tiene botones para ellos):
     P        -> paro total (igual que X)
     A        -> bocina
     0..9     -> velocidad (0 = lenta ... 9 = rápida)

   Cada lado recuerda qué botones están apretados. Si aprietas "adelante" y
   "atrás" del mismo lado a la vez, ese lado se queda quieto, y al soltar uno
   de los dos sigue con el que queda apretado.
   =============================================================================
   === PINES DRYBOT (Arduino Mega 2560) ===

MOTORES (drivers ZS-X11H)
Rueda                     PWM   DIR(Z/F)  PARE(BRAKE)  Invertido
Delantera Izquierda        5      24         28          no
Trasera Izquierda AZUL     6      25         29          sí
Delantera Derecha          2       9         26          no
Trasera Derecha            3      10         27          no

BLUETOOTH HC-05 (Serial1, 9600 baudios)
TXD del módulo   -> pin 19 (RX1)
RXD del módulo   <- pin 18 (TX1)  con divisor 1 kΩ / 2 kΩ
STATE            -> pin 40
VCC              -> 5V
GND              -> GND
EN               -> sin conectar

OTROS
Buzzer (bocina)  -> pin 4
LED / luces      -> pin A5

RESERVADOS
Pines 0 y 1      -> USB / Monitor Serie (no conectar nada) */

#define Consola Serial1   // Bluetooth HC-05/HC-06 en Serial1 (pines 19 RX, 18 TX)

const int buzPin = 4;     // Pin del buzzer
const int ledPin = A5;    // Pin del LED / luces

// --- Seguridad opcional: pin STATE del HC-05 ---------------------------------
// Con este protocolo (apretar / soltar) hay un riesgo: si el Bluetooth se corta
// con un botón apretado, nunca llega el "soltar" y el carro sigue andando.
// El HC-05 tiene una patita STATE que está en HIGH mientras hay un celular
// conectado. Si la conectas a un pin del Arduino y lo pones aquí, el carro
// frena solo al perder la conexión. -1 = no se usa.
const int PIN_BT_STATE = 40;      // patita STATE del HC-05 conectada al pin 40 (-1 = no se usa)

struct Motor {
  uint8_t     pinPWM;     // velocidad -> entrada PWM del driver
  uint8_t     pinDIR;     // sentido   -> entrada Z/F (DIR) del driver
  uint8_t     pinPARE;    // freno     -> entrada BRAKE del driver
  bool        invertido;  // true = invertir el sentido de esta rueda
  const char *nombre;
};

// Motores ordenados por lado: [0,1] = IZQUIERDA | [2,3] = DERECHA
Motor motores[4] = {
// PWM  DIR  PARE  invertido  nombre
  { 11,   30,  34,  true,     "Delantera Izquierda" },    // índice 0: lado izquierdo
  { 6,   25,  29,  true,      "Trasera Izquierda AZUL" }, // índice 1: lado izquierdo
  { 2,   9,   26,  false,     "Delantera Derecha" },      // índice 2: lado derecho
  { 3,   10,  27,  false,     "Trasera Derecha" }         // índice 3: lado derecho
};

const uint8_t PARE_ACTIVO = LOW;     // en el ZS-X11H el freno se activa en LOW

// --- Velocidad -----------------------------------------------------------------
int valSpeed = 180;                  // velocidad de operación (0 a 255)
const int VEL_MIN = 60;              // velocidad con la tecla '0'
const int VEL_MAX = 255;             // velocidad con la tecla '9'
const int PWM_MINIMO = 30;           // por debajo de esto el motor no se mueve

// Pausa al cambiar de sentido un lado (los motores sin sensores no deben
// invertirse de golpe mientras giran).
const unsigned long PAUSA_CAMBIO_SENTIDO_MS = 150;

/* =============================================================================
   ESTADO DE LOS BOTONES
   =============================================================================
   Se guarda qué botones están apretados en cada lado. La velocidad de cada
   lado se calcula a partir de eso (ver calcularLado()).
*/
bool izqAdelante = false;   // W apretado
bool izqAtras    = false;   // S apretado
bool derAdelante = false;   // E apretado
bool derAtras    = false;   // D apretado

int velIzq = 0;             // velocidad que tiene ahora el lado izquierdo (-255..255)
int velDer = 0;             // velocidad que tiene ahora el lado derecho  (-255..255)

/* =============================================================================
   FUNCIONES DE CONTROL DE MOTORES
   ============================================================================= */

// Activa (true) o suelta (false) el freno de un motor.
void pareMotor(uint8_t i, bool frenar) {
  uint8_t libre = (PARE_ACTIVO == HIGH) ? LOW : HIGH;
  digitalWrite(motores[i].pinPARE, frenar ? PARE_ACTIVO : libre);
}

void pareActivar() {
  for (uint8_t i = 0; i < 4; i++) pareMotor(i, true);
}

// Da velocidad con signo a UN motor: + adelante, - atrás, 0 = quieto y frenado.
// Cada motor tiene su propio freno, así un lado puede quedar frenado mientras
// el otro gira (necesario para que el tanque pivote).
void aplicarMotor(uint8_t i, int v) {
  const Motor &m = motores[i];

  if (v == 0) {
    analogWrite(m.pinPWM, 0);
    pareMotor(i, true);                          // quieto = frenado
    return;
  }

  bool adelante = (v > 0);
  if (m.invertido) adelante = !adelante;
  digitalWrite(m.pinDIR, adelante ? HIGH : LOW);

  int pwm = constrain(abs(v), PWM_MINIMO, 255);
  pareMotor(i, false);                           // soltar el freno
  analogWrite(m.pinPWM, pwm);
}

// Aplica una velocidad a los 2 motores de un lado.
void aplicarLado(bool izquierdo, int v) {
  if (izquierdo) { aplicarMotor(0, v); aplicarMotor(1, v); }
  else           { aplicarMotor(2, v); aplicarMotor(3, v); }
}

// ¿El lado pasa de adelante a atrás o al revés?
bool cambiaSentido(int actual, int nuevo) {
  return (actual > 0 && nuevo < 0) || (actual < 0 && nuevo > 0);
}

// Lleva un lado a la velocidad nueva. Si cambia de sentido, primero lo
// detiene un momento.
void actualizarLado(bool izquierdo, int nueva) {
  int &actual = izquierdo ? velIzq : velDer;     // referencia a velIzq o velDer
  if (nueva == actual) return;                   // no cambió nada

  if (cambiaSentido(actual, nueva)) {
    aplicarLado(izquierdo, 0);
    delay(PAUSA_CAMBIO_SENTIDO_MS);
  }
  aplicarLado(izquierdo, nueva);
  actual = nueva;
}

// Velocidad de un lado según sus dos botones.
int calcularLado(bool adelante, bool atras) {
  if (adelante && !atras) return  valSpeed;
  if (atras && !adelante) return -valSpeed;
  return 0;                                      // ninguno, o los dos a la vez
}

// Recalcula los dos lados a partir de los botones y los aplica.
void actualizarMotores() {
  actualizarLado(true,  calcularLado(izqAdelante, izqAtras));
  actualizarLado(false, calcularLado(derAdelante, derAtras));
}

// Paro total: suelta todos los botones y frena.
void paroTotal() {
  izqAdelante = izqAtras = derAdelante = derAtras = false;
  actualizarMotores();
}

/* =============================================================================
   PROCESADOR DE COMANDOS
   ============================================================================= */
void executeCommand(char command) {
  switch (command) {
    // --- LADO IZQUIERDO ---
    case 'W': izqAdelante = true;  break;   // izquierdo adelante (apretar)
    case 'w': izqAdelante = false; break;   // izquierdo adelante (soltar)
    case 'S': izqAtras    = true;  break;   // izquierdo atrás (apretar)
    case 's': izqAtras    = false; break;   // izquierdo atrás (soltar)

    // --- LADO DERECHO ---
    case 'E': derAdelante = true;  break;   // derecho adelante (apretar)
    case 'e': derAdelante = false; break;   // derecho adelante (soltar)
    case 'D': derAtras    = true;  break;   // derecho atrás (apretar)
    case 'd': derAtras    = false; break;   // derecho atrás (soltar)

    // --- DETENER TODO ---
    // X frena todo y "suelta" los 4 botones, por si alguno quedó pegado
    // (por ejemplo, si se perdió una letra de soltar). La x de soltar no
    // necesita hacer nada: el carro ya está detenido.
    case 'X':
    case 'P':                               // P también sirve como paro total
      paroTotal();
      Serial.println("PARO TOTAL");
      return;
    case 'x':
      return;

    // --- EXTRAS ---

    case 'A':                               // bocina
      digitalWrite(buzPin, HIGH); delay(150);
      digitalWrite(buzPin, LOW);  delay(80);
      digitalWrite(buzPin, HIGH); delay(200);
      digitalWrite(buzPin, LOW);
      return;

    case '0': case '1': case '2': case '3': case '4':
    case '5': case '6': case '7': case '8': case '9':
      valSpeed = map(command - '0', 0, 9, VEL_MIN, VEL_MAX);
      break;                                // se aplica en marcha abajo

    default:
      return;                               // otros caracteres (\r, \n...): ignorar
  }

  actualizarMotores();

  // Mensaje de control por el Monitor Serie (USB, 115200)
  Serial.print("Comando "); Serial.print(command);
  Serial.print("  -> izq "); Serial.print(velIzq);
  Serial.print("  der ");    Serial.println(velDer);
}

/* =============================================================================
   SETUP Y LOOP
   ============================================================================= */
void setup() {
  Serial.begin(115200);
  Consola.begin(9600);                    // Bluetooth en Serial1 (pines 19 RX, 18 TX)

  pinMode(buzPin, OUTPUT);
  pinMode(ledPin, OUTPUT);
  digitalWrite(buzPin, LOW);
  digitalWrite(ledPin, LOW);

  for (uint8_t i = 0; i < 4; i++) {
    pinMode(motores[i].pinPARE, OUTPUT);
    pinMode(motores[i].pinPWM, OUTPUT);
    pinMode(motores[i].pinDIR, OUTPUT);
    analogWrite(motores[i].pinPWM, 0);
  }
  pareActivar();                          // todo frenado al encender

  if (PIN_BT_STATE >= 0) pinMode(PIN_BT_STATE, INPUT);

  // Frecuencia PWM ~3,9 kHz para los drivers ZS-X11H
  //   Timer 3 -> pines 2, 3, 5    Timer 4 -> pines 6, 7, 8
  TCCR3B = (TCCR3B & 0b11111000) | 0x02;
  TCCR4B = (TCCR4B & 0b11111000) | 0x02;

  Serial.println("Tanque listo: W/S lado izquierdo, E/D lado derecho.");
}

void loop() {
  // 1) Procesar todo lo que llegó por Bluetooth
  while (Consola.available() > 0) {
    executeCommand(Consola.read());
  }

  // 2) Pruebas desde el PC: las mismas letras por el Monitor Serie
  while (Serial.available() > 0) {
    executeCommand(Serial.read());
  }

  // 3) Seguridad: si se pierde la conexión Bluetooth, frenar
  if (PIN_BT_STATE >= 0 && digitalRead(PIN_BT_STATE) == LOW && (velIzq != 0 || velDer != 0)) {
    paroTotal();
    Serial.println("Bluetooth desconectado: carro detenido.");
  }
}
