/* =============================================================================
   CARRO ROBOT 4 RUEDAS — Control Tipo Tanque por Bluetooth (Dual Stick)
   Arduino Mega 2560 + 4 drivers ZS-X11H + Bluetooth Serial1 (Pines 19 RX, 18 TX)
   ============================================================================= */

#include <EEPROM.h>

#define Consola Serial1  // Bluetooth en Serial1 (Pin 19 RX1, Pin 18 TX1)

// --- MAPEO DE COMANDOS GAMEPAD ---
#define CMD_FORWARD  'F'  // Lado Izquierdo Adelante
#define CMD_BACKWARD 'B'  // Lado Izquierdo Atrás
#define CMD_LEFT     'L'  // Detener Lado Izquierdo
#define CMD_RIGHT    'R'  // Detener Lado Derecho
#define CMD_TRIANGLE 'T'  // Lado Derecho Adelante
#define CMD_CROSS    'X'  // Lado Derecho Atrás
#define CMD_CIRCLE   'C'  // Detener Lado Derecho
#define CMD_SQUARE   'S'  // Parada Total (Freno de Mano)
#define CMD_START    'A'  // Bocina / Buzzer
#define CMD_PAUSE    'P'  // Parada Total

// --- PINOUT ---
const int buzPin = 4;   // Pin del buzzer
const int ledPin = A5;  // Pin de luces LED

struct Motor {
  uint8_t     pinPWM;
  uint8_t     pinDIR;
  uint8_t     pinPARE;
  bool        invertido;
  const char *nombre;
};

// Asignación por Lados: 0 y 1 = IZQUIERDA | 2 y 3 = DERECHA
Motor motores[4] = {
// PWM  DIR  PARE  invertido  nombre
  { 2,   9,   26,  false,     "delantera izquierda" },    // Índice 0: Izquierda
  { 6,   25,  29,  true,      "trasera izquierda AZUL" }, // Índice 1: Izquierda
  { 5,   24,  28,  true,      "delantera derecha" },      // Índice 2: Derecha
  { 3,   10,  27,  false,     "trasera derecha" }         // Índice 3: Derecha
};

const uint8_t PARE_ACTIVO = LOW;

// --- VARIABLES DE ESTADO Y VELOCIDAD ---
int valSpeed = 180;                           // Velocidad de trabajo (0 a 255)
int velIzq = 0;                               // Estado actual de velocidad izquierda
int velDer = 0;                               // Estado actual de velocidad derecha
float ajuste[4] = { 1.00, 0.55, 0.88, 1.00 }; // Calibración por motor

/* =============================================================================
   CONTROL DE MOTORES (CAPA BAJA)
   ============================================================================= */
void pareMotor(uint8_t i, bool frenar) {
  uint8_t libre = (PARE_ACTIVO == HIGH) ? LOW : HIGH;
  digitalWrite(motores[i].pinPARE, frenar ? PARE_ACTIVO : libre);
}

void pareActivar() { for (uint8_t i = 0; i < 4; i++) pareMotor(i, true);  }
void pareLiberar() { for (uint8_t i = 0; i < 4; i++) pareMotor(i, false); }

void aplicarMotor(uint8_t i, int v) {
  const Motor &m = motores[i];

  bool adelante = (v >= 0);
  if (m.invertido) adelante = !adelante;
  digitalWrite(m.pinDIR, adelante ? HIGH : LOW);

  int pwm = (int)(abs(v) * ajuste[i] + 0.5);
  if (v != 0 && pwm < 30) pwm = 30; 
  pwm = constrain(pwm, 0, 255);
  analogWrite(m.pinPWM, v == 0 ? 0 : pwm);
}

void moverLados(int izq, int der) {
  if (izq == 0 && der == 0) {
    for (uint8_t i = 0; i < 4; i++) aplicarMotor(i, 0);
    pareActivar();
  } else {
    pareLiberar();
    aplicarMotor(0, izq); // Delantera Izquierda
    aplicarMotor(1, izq); // Trasera Izquierda AZUL
    aplicarMotor(2, der); // Delantera Derecha
    aplicarMotor(3, der); // Trasera Derecha
  }
}

/* =============================================================================
   PROCESADOR DE COMANDOS TIPO TANQUE
   ============================================================================= */
void executeCommand(char command) {
  switch (command) {
    // --- LADO IZQUIERDO ---
    case CMD_FORWARD:
      velIzq = valSpeed;
      break;
    case CMD_BACKWARD:
      velIzq = -valSpeed;
      break;
    case CMD_LEFT:
    case 'f': // Soporte si la app envía minúscula al soltar
    case 'b':
      velIzq = 0;
      break;

    // --- LADO DERECHO ---
    case CMD_TRIANGLE:
      velDer = valSpeed;
      break;
    case CMD_CROSS:
      velDer = -valSpeed;
      break;
    case CMD_CIRCLE:
    case CMD_RIGHT:
    case 't': // Soporte si la app envía minúscula al soltar
    case 'x':
      velDer = 0;
      break;

    // --- PARADA GENERAL Y ACCESORIOS ---
    case CMD_SQUARE:
    case CMD_PAUSE:
      velIzq = 0;
      velDer = 0;
      break;

    case CMD_START:
      digitalWrite(buzPin, HIGH); delay(150);
      digitalWrite(buzPin, LOW);  delay(80);
      digitalWrite(buzPin, HIGH); delay(200);
      digitalWrite(buzPin, LOW);
      break;
  }

  // Actualiza los motores con los nuevos valores de cada lado
  moverLados(velIzq, velDer);
}

/* =============================================================================
   SETUP Y LOOP
   ============================================================================= */
void setup() {
  Serial.begin(115200);  // Monitor Serie USB
  Consola.begin(9600);   // Bluetooth HC-05/HC-06 en Serial1 (pines 19 RX, 18 TX)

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

  // Ajuste de timers PWM en Arduino Mega para drivers ZS-X11H
  TCCR3B = (TCCR3B & 0b11111000) | 0x02;
  TCCR4B = (TCCR4B & 0b11111000) | 0x02;

  pareActivar();
}

void loop() {
  if (Consola.available() > 0) {
    char command = Consola.read();
    executeCommand(command);
  }
}