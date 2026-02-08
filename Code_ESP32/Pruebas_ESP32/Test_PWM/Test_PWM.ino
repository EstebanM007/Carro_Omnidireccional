/*
  Test de todos los pines PWM en ESP32 usando analogWrite()
  Conecta un LED azul (sin resistencia) a cada pin de la lista.
*/

const int pwmPins[] = {
  2, 4, 5, 13, 14, 16,
  17, 18, 19, 21, 22, 23, 25, 26,
  27, 32, 33,
};
const int numPins = sizeof(pwmPins) / sizeof(pwmPins[0]);

void setup() {
  // Inicializamos cada pin como salida PWM
  for (int i = 0; i < numPins; i++) {
    pinMode(pwmPins[i], OUTPUT);
  }
}

void loop() {
  // Prueba individual: enciende cada LED al máximo (255) por 200 ms
  for (int i = 0; i < numPins; i++) {
    analogWrite(pwmPins[i], 255);  // duty máximo
    delay(200);
    analogWrite(pwmPins[i], 0);    // apaga
  }

  // Fade simultáneo: sube y baja duty de 0→255→0 en todos
  // con paso de 16 para que dure unos 3 s en total
  for (int duty = 0; duty <= 255; duty += 16) {
    for (int i = 0; i < numPins; i++) {
      analogWrite(pwmPins[i], duty);
    }
    delay(50);
  }
  for (int duty = 255; duty >= 0; duty -= 16) {
    for (int i = 0; i < numPins; i++) {
      analogWrite(pwmPins[i], duty);
    }
    delay(50);
  }
}
