/* =============================================================================
   CARRO ROBOT 4 RUEDAS — Control Tipo Tanque Independiente
   Arduino Mega 2560 + 4 drivers ZS-X11H + Bluetooth Serial1 (Pines 19 RX, 18 TX)
   ============================================================================= */

#define Consola Serial1 // Bluetooth HC-05/HC-06 en Serial1

const int buzPin = 4;   // Pin del buzzer
const int ledPin = A5;  // Pin del LED / Luces

struct Motor {
  uint8_t     pinPWM;
  uint8_t     pinDIR;
  uint8_t     pinPARE;
  bool        invertido;
  const char *nombre;
};

// Map de motores ordenados por lados: [0,1] = IZQUIERDA | [2,3] = DERECHA
Motor motores[4] = {
// PWM  DIR  PARE  invertido  nombre
  { 5,   24,  28,  false,     "Delantera Izquierda" },    // Índice 0: Lado Izquierdo
  { 6,   25,  29,  true,      "Trasera Izquierda AZUL" }, // Índice 1: Lado Izquierdo
  { 2,   9,   26,  false,     "Delantera Derecha" },      // Índice 2: Lado Derecho
  { 3,   10,  27,  false,     "Trasera Derecha" }         // Índice 3: Lado Derecho
};

const uint8_t PARE_ACTIVO = LOW;

int valSpeed = 180; // Velocidad de operación (0 a 255)
int velIzq = 0;     // Estado de movimiento lado izquierdo
int velDer = 0;     // Estado de movimiento lado derecho

/* =============================================================================
   FUNCIONES DE CONTROL DE MOTORES
   ============================================================================= */
void pareMotor(uint8_t i, bool frenar) {
  uint8_t libre = (PARE_ACTIVO == HIGH) ? LOW : HIGH;
  digitalWrite(motores[i].pinPARE, frenar ? PARE_ACTIVO : libre);
}

void pareActivar() { 
  for (uint8_t i = 0; i < 4; i++) pareMotor(i, true);  
}

void pareLiberar() { 
  for (uint8_t i = 0; i < 4; i++) pareMotor(i, false); 
}

void aplicarMotor(uint8_t i, int v) {
  const Motor &m = motores[i];

  bool adelante = (v >= 0);
  if (m.invertido) adelante = !adelante;
  digitalWrite(m.pinDIR, adelante ? HIGH : LOW);

  int pwm = abs(v);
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
    // Aplica velocidad al Lado Izquierdo (Índices 0 y 1)
    aplicarMotor(0, izq); 
    aplicarMotor(1, izq); 
    
    // Aplica velocidad al Lado Derecho (Índices 2 y 3)
    aplicarMotor(2, der); 
    aplicarMotor(3, der); 
  }
}

/* =============================================================================
   PROCESADOR DE COMANDOS GAMEPAD
   ============================================================================= */
void executeCommand(char command) {
  switch (command) {
    // --- LADO IZQUIERDO ---
    case 'F': velIzq = valSpeed;  break; // FORWARD: Izquierda Adelante
    case 'B': velIzq = -valSpeed; break; // BACKWARD: Izquierda Atrás
    case 'L': velIzq = 0;         break; // LEFT: Parar Lado Izquierdo
    case 'f': velIzq = 0;         break; // Al soltar F
    case 'b': velIzq = 0;         break; // Al soltar B

    // --- LADO DERECHO ---
    case 'T': velDer = valSpeed;  break; // TRIANGLE: Derecha Adelante
    case 'X': velDer = -valSpeed; break; // CROSS: Derecha Atrás
    case 'C': velDer = 0;         break; // CIRCLE: Parar Lado Derecho
    case 't': velDer = 0;         break; // Al soltar T
    case 'x': velDer = 0;         break; // Al soltar X

    // --- FRENO TOTAL Y EXTRAS ---
    case 'S': // SQUARE: Paro total
    case 'P': // PAUSE: Paro total
      velIzq = 0;
      velDer = 0;
      break;

    case 'A': // START: Bocina
      digitalWrite(buzPin, HIGH); delay(150);
      digitalWrite(buzPin, LOW);  delay(80);
      digitalWrite(buzPin, HIGH); delay(200);
      digitalWrite(buzPin, LOW);
      break;
  }

  moverLados(velIzq, velDer);
}

/* =============================================================================
   SETUP Y LOOP
   ============================================================================= */
void setup() {
  Serial.begin(115200);
  Consola.begin(9600); // Bluetooth en Serial1 (pines 19 RX, 18 TX)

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

  // Frecuencia PWM optimizada para Mega y drivers ZS-X11H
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