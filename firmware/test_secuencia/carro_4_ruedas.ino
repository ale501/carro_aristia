// Carro de 4 ruedas, un driver ZS-X11F por rueda, Arduino Mega 2560
// Secuencia: avanza 3 s -> se detiene -> gira -> se detiene -> avanza 3 s -> se detiene
// Las 2 ruedas de cada lado se mueven juntas (como un tanque).

// ===== PINES (cámbialos para que coincidan con tu cableado) =====
// Orden de las ruedas: 0 = delantera izquierda, 1 = trasera izquierda,
//                      2 = delantera derecha,   3 = trasera derecha
// PWM tiene que ir en pines PWM del Mega (2 al 13 o 44 al 46).
const int PIN_PWM[4]   = {9, 10, 11, 12};
const int PIN_DIR[4]   = {22, 24, 26, 28};
const int PIN_BRAKE[4] = {23, 25, 27, 29};

// Sentido "adelante" de cada rueda. Normalmente las del lado izquierdo van
// en HIGH y las del derecho en LOW. Si una rueda gira al revés, cambia SOLO la suya.
const int ADELANTE[4] = {HIGH, HIGH, LOW, LOW};

// Nivel del freno. Si las ruedas no se mueven, intercambia HIGH y LOW.
const int FRENO_ON  = HIGH;
const int FRENO_OFF = LOW;

// ===== AJUSTES =====
const unsigned long TIEMPO_AVANCE = 3000; // ms hacia adelante
const unsigned long TIEMPO_GIRO   = 2000; // ms girando: ajústalo a prueba y error
const unsigned long PAUSA         = 1000; // ms detenido antes de cambiar de sentido
const unsigned long ESPERA_INICIO = 3000; // ms para dejar el carro en el suelo

const int VEL_AVANCE = 150; // velocidad hacia adelante (0-255)
const int VEL_GIRO   = 140; // velocidad al girar (0-255)
const int VEL_MIN    = 60;  // desde aquí parte la rampa, para que el motor no se trabe

int contrario(int nivel) {
  return nivel == HIGH ? LOW : HIGH;
}

// Mueve el carro durante "duracion" ms.
// velIzq / velDer: positivo = adelante, negativo = atrás, 0 = detenido (rango -255 a 255)
void mover(int velIzq, int velDer, unsigned long duracion) {
  int objetivo[4];
  int vel[4];

  for (int i = 0; i < 4; i++) {
    int v = (i < 2) ? velIzq : velDer;   // ruedas 0 y 1 = izquierda, 2 y 3 = derecha
    digitalWrite(PIN_DIR[i], v >= 0 ? ADELANTE[i] : contrario(ADELANTE[i]));
    objetivo[i] = abs(v);
    vel[i] = min(VEL_MIN, objetivo[i]);
  }

  unsigned long inicio = millis();
  while (millis() - inicio < duracion) {
    for (int i = 0; i < 4; i++) {
      vel[i] = min(vel[i] + 2, objetivo[i]);  // rampa de subida suave
      analogWrite(PIN_PWM[i], vel[i]);
    }
    delay(10);
  }
}

// Corta la velocidad de las 4 ruedas y espera a que el carro se detenga
void detener() {
  for (int i = 0; i < 4; i++) {
    analogWrite(PIN_PWM[i], 0);
  }
  delay(PAUSA);
}

void setup() {
  for (int i = 0; i < 4; i++) {
    pinMode(PIN_PWM[i], OUTPUT);
    pinMode(PIN_DIR[i], OUTPUT);
    pinMode(PIN_BRAKE[i], OUTPUT);
    analogWrite(PIN_PWM[i], 0);
    digitalWrite(PIN_BRAKE[i], FRENO_OFF);
  }

  delay(ESPERA_INICIO);

  mover(VEL_AVANCE, VEL_AVANCE, TIEMPO_AVANCE);  // 1. adelante 3 s
  detener();

  mover(VEL_GIRO, -VEL_GIRO, TIEMPO_GIRO);       // 2. gira sobre su eje
  // Alternativa si se traba: girar solo con las ruedas de un lado
  // mover(VEL_GIRO, 0, TIEMPO_GIRO);
  detener();

  mover(VEL_AVANCE, VEL_AVANCE, TIEMPO_AVANCE);  // 3. adelante 3 s
  detener();
}

void loop() {
  // vacío: la secuencia corre una sola vez.
  // Para repetirla, presiona RESET en el Arduino.
}
