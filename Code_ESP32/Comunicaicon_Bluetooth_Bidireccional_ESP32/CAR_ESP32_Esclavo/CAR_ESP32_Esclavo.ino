/*
=======================================================
ESP32 ESCLAVO - CARRO OMNIDIRECCIONAL (RESPUESTA INMEDIATA)
Receptor y controlador de motores via Bluetooth
CADA COMANDO SE EJECUTA INMEDIATAMENTE AL RECIBIRLO
=======================================================
*/

#include "BluetoothSerial.h"

// Configuración Bluetooth
BluetoothSerial SerialBT;

// =================== DEFINICIÓN DE PINES ===================
// Módulo 1 TB6612FNG
#define PWMA_ONE 5
#define AIN2_ONE 18 //  Motor Derecho Delantero
#define AIN1_ONE 19
#define BIN1_ONE 21 // Motor Izquierdo Delantero
#define BIN2_ONE 22
#define PWMB_ONE 23

// Módulo 2 TB6612FNG
#define PWMA_TWO 32
#define AIN2_TWO 25 //  Motor Izquierdo Trasero
#define AIN1_TWO 26
#define BIN1_TWO 27 // Motor Derecho Trasero
#define BIN2_TWO 14
#define PWMB_TWO 13

// LEDs
#define LEDFD 17    // LED Direccional Derecha
#define LEDFI 16    // LED Direccional Izquierda
#define LEDRED 2    // LED Rojo (Estado)

// =================== VARIABLES GLOBALES ===================
int pwmValue = 150;           // Velocidad inicial
bool motorMoving = false;     // Estado del movimiento
bool ledsOn = false;          // Estado LEDs principales
unsigned long lastCommandTime = 0;
const unsigned long STOP_TIMEOUT = 150; // Timeout para detener motores

// Variables para LEDs direccionales
unsigned long ledFDTimer = 0;
unsigned long ledFITimer = 0;
bool ledFDActive = false;
bool ledFIActive = false;
const unsigned long LED_DURATION = 3000;

void setup() {
  Serial.begin(115200);
  
  // Inicializar pines de motores
  initializeMotorPins();
  
  // Inicializar LEDs
  initializeLEDs();
  
  // Inicializar Bluetooth
  SerialBT.begin("ESP32-Slave");
  
  Serial.println("ESP32 Esclavo iniciado - MODO RESPUESTA INMEDIATA");
}

void loop() {
  // Procesar comandos Bluetooth (prioridad máxima)
  handleBluetoothCommands();
  
  // Manejar LEDs direccionales
  handleDirectionalLEDs();
  
  // Control del LED rojo
  handleStatusLED();
  
  // Verificar timeout de comandos
  checkMotorTimeout();
  
  delay(5); // Delay mínimo para máxima respuesta
}

// =================== INICIALIZACIÓN ===================
void initializeMotorPins() {
  // Módulo 1
  pinMode(PWMA_ONE, OUTPUT);
  pinMode(AIN1_ONE, OUTPUT);
  pinMode(AIN2_ONE, OUTPUT);
  pinMode(BIN1_ONE, OUTPUT);
  pinMode(BIN2_ONE, OUTPUT);
  pinMode(PWMB_ONE, OUTPUT);
  
  // Módulo 2
  pinMode(PWMA_TWO, OUTPUT);
  pinMode(AIN1_TWO, OUTPUT);
  pinMode(AIN2_TWO, OUTPUT);
  pinMode(BIN1_TWO, OUTPUT);
  pinMode(BIN2_TWO, OUTPUT);
  pinMode(PWMB_TWO, OUTPUT);
  
  stopAllMotors();
}

void initializeLEDs() {
  pinMode(LEDFD, OUTPUT);
  pinMode(LEDFI, OUTPUT);
  pinMode(LEDRED, OUTPUT);
  
  digitalWrite(LEDFD, LOW);
  digitalWrite(LEDFI, LOW);
  digitalWrite(LEDRED, HIGH);
}

// =================== MANEJO DE BLUETOOTH ===================
void handleBluetoothCommands() {
  // Leer CARÁCTER POR CARÁCTER para respuesta inmediata
  if (SerialBT.available()) {
    char command = SerialBT.read();
    
    // Actualizar tiempo del último comando
    lastCommandTime = millis();
    
    // Procesar comando INMEDIATAMENTE
    executeCommand(command);
  }
}

void executeCommand(char cmd) {
  // Reset del estado de movimiento
  motorMoving = false;
  
  // Convertir a minúscula si es necesario
  if(cmd >= 'A' && cmd <= 'Z') {
    cmd = cmd + 32;
  }
  
  switch(cmd) {
    // Movimientos básicos
    case 'w': moveForward(); motorMoving = true; break;
    case 's': moveBackward(); motorMoving = true; break;
    case 'd': moveRight(); motorMoving = true; break;
    case 'a': moveLeft(); motorMoving = true; break;
    
    // Rotaciones (comandos cambiados)
    case 'h': rotateRight(); motorMoving = true; break;   // h = rotar derecha (era j)
    case 'j': rotateLeft(); motorMoving = true; break;    // j = rotar izquierda (era k)
    
    // Movimientos diagonales (comandos cambiados)
    case 'i': moveLeftForward(); motorMoving = true; break;   // i = diagonal adel-izq (era o)
    case 'o': moveRightForward(); motorMoving = true; break;  // o = diagonal adel-der (era p)
    case 'k': moveLeftBackward(); motorMoving = true; break;  // k = diagonal atrás-izq (era l)
    case 'l': moveRightBackward(); motorMoving = true; break; // l = diagonal atrás-der (era ñ)
    
    // Control de velocidad
    case 'e': increasePWM(); break;
    case 'q': decreasePWM(); break;
    
    // Control de LEDs
    case 'c': toggleDirectionalRight(); break;
    case 'z': toggleDirectionalLeft(); break;
    case 'x': toggleBothLEDs(); break;
    
    // Comando especial
    case 'I': handleInitCommand(); break;
    
    // Detener con espacio o cualquier otro comando
    default: 
      stopAllMotors();
      break;
  }
  
  // Si no hay movimiento, detener motores después de un timeout muy corto
  if(!motorMoving) {
    stopAllMotors();
  }
}

void handleInitCommand() {
  digitalWrite(LEDRED, LOW);
  SerialBT.println("READY");
}

// =================== FUNCIONES DE MOVIMIENTO ===================
void moveForward() {
  // Motor A1 (frontal Derecho) - ADELANTE
  digitalWrite(AIN1_ONE, LOW);
  digitalWrite(AIN2_ONE, HIGH);
  analogWrite(PWMA_ONE, pwmValue);

  // Motor B1 (frontal Izquierdo) - ADELANTE
  digitalWrite(BIN1_ONE, HIGH);
  digitalWrite(BIN2_ONE, LOW);
  analogWrite(PWMB_ONE, pwmValue);

  // Motor A2 (trasero Izquierdo) - ADELANTE
  digitalWrite(AIN1_TWO, HIGH);
  digitalWrite(AIN2_TWO, LOW);
  analogWrite(PWMA_TWO, pwmValue);

  // Motor B2 (trasero Derecho) - ADELANTE
  digitalWrite(BIN1_TWO, LOW);
  digitalWrite(BIN2_TWO, HIGH);
  analogWrite(PWMB_TWO, pwmValue);
}

void moveBackward() {
  // Motor A1 (frontal Derecho) - ATRÁS
  digitalWrite(AIN1_ONE, HIGH);
  digitalWrite(AIN2_ONE, LOW);
  analogWrite(PWMA_ONE, pwmValue);

  // Motor B1 (frontal Izquierdo) - ATRÁS
  digitalWrite(BIN1_ONE, LOW);
  digitalWrite(BIN2_ONE, HIGH);
  analogWrite(PWMB_ONE, pwmValue);

  // Motor A2 (trasero Izquierdo) - ATRÁS
  digitalWrite(AIN1_TWO, LOW);
  digitalWrite(AIN2_TWO, HIGH);
  analogWrite(PWMA_TWO, pwmValue);

  // Motor B2 (trasero Derecho) - ATRÁS
  digitalWrite(BIN1_TWO, HIGH);
  digitalWrite(BIN2_TWO, LOW);
  analogWrite(PWMB_TWO, pwmValue);
}

void moveLeft() {
  // Movimiento lateral izquierdo
  // Motor A1 (frontal Derecho) - hacia atrás
  digitalWrite(AIN1_ONE, LOW);
  digitalWrite(AIN2_ONE, HIGH);
  analogWrite(PWMA_ONE, pwmValue);

  // Motor B1 (frontal Izquiedo) - hacia adelante  
  digitalWrite(BIN1_ONE, LOW);
  digitalWrite(BIN2_ONE, HIGH);
  analogWrite(PWMB_ONE, pwmValue);

  // Motor A2 (trasero Izquierdo) - hacia adelante
  digitalWrite(AIN1_TWO, LOW);
  digitalWrite(AIN2_TWO, HIGH);
  analogWrite(PWMA_TWO, pwmValue);

  // Motor B2 (trasero Derecho) - hacia atrás
  digitalWrite(BIN1_TWO, LOW);
  digitalWrite(BIN2_TWO, HIGH);
  analogWrite(PWMB_TWO, pwmValue);
}

void moveRight() {
  // Movimiento lateral derecho
  // Motor A1 (frontal Derecho) - hacia adelante
  digitalWrite(AIN1_ONE, HIGH);
  digitalWrite(AIN2_ONE, LOW);
  analogWrite(PWMA_ONE, pwmValue);

  // Motor B1 (frontal Izquiedo) - hacia atrás
  digitalWrite(BIN1_ONE, HIGH);
  digitalWrite(BIN2_ONE, LOW);
  analogWrite(PWMB_ONE, pwmValue);

  // Motor A2 (trasero Izquierdo) - hacia atrás  
  digitalWrite(AIN1_TWO, HIGH);
  digitalWrite(AIN2_TWO, LOW);
  analogWrite(PWMA_TWO, pwmValue);

  // Motor B2 (trasero Derecho) - hacia adelante
  digitalWrite(BIN1_TWO, HIGH);
  digitalWrite(BIN2_TWO, LOW);
  analogWrite(PWMB_TWO, pwmValue);
}

void rotateRight() {
  // Rotación horizontal
  // Motor A1 (frontal Derecho) - hacia atras
  digitalWrite(AIN1_ONE, HIGH);
  digitalWrite(AIN2_ONE, LOW);
  analogWrite(PWMA_ONE, pwmValue);

  // Motor B1 (frontal Izquiedo) - hacia adelante
  digitalWrite(BIN1_ONE, HIGH);
  digitalWrite(BIN2_ONE, LOW);
  analogWrite(PWMB_ONE, pwmValue);

  // Motor A2 (trasero Izquierdo) - hacia atrás
  digitalWrite(AIN1_TWO, LOW);
  digitalWrite(AIN2_TWO, HIGH);
  analogWrite(PWMA_TWO, pwmValue);

  // Motor B2 (trasero Derecho) - hacia adelante
  digitalWrite(BIN1_TWO, LOW);
  digitalWrite(BIN2_TWO, HIGH);
  analogWrite(PWMB_TWO, pwmValue);
}

void rotateLeft() {
  // Rotación horizontal
  // Motor A1 (frontal Derecho) - hacia adelante
  digitalWrite(AIN1_ONE, LOW);
  digitalWrite(AIN2_ONE, HIGH);
  analogWrite(PWMA_ONE, pwmValue);

  // Motor B1 (frontal Izquiedo) - hacia atras
  digitalWrite(BIN1_ONE, LOW);
  digitalWrite(BIN2_ONE, HIGH);
  analogWrite(PWMB_ONE, pwmValue);

  // Motor A2 (trasero Izquierdo) - hacia adelante
  digitalWrite(AIN1_TWO, HIGH);
  digitalWrite(AIN2_TWO, LOW);
  analogWrite(PWMA_TWO, pwmValue);

  // Motor B2 (trasero Derecho) - hacia atras
  digitalWrite(BIN1_TWO, HIGH);
  digitalWrite(BIN2_TWO, LOW);
  analogWrite(PWMB_TWO, pwmValue);
}

void moveLeftForward() {
  // Motor A1 - PARADO
  digitalWrite(AIN1_ONE, LOW);
  digitalWrite(AIN2_ONE, HIGH);
  analogWrite(PWMA_ONE, 0);

  // Motor B1 - ADELANTE
  digitalWrite(BIN1_ONE, LOW);
  digitalWrite(BIN2_ONE, LOW);
  analogWrite(PWMB_ONE, pwmValue);

  // Motor A2 - ADELANTE
  digitalWrite(AIN1_TWO, HIGH);
  digitalWrite(AIN2_TWO, LOW);
  analogWrite(PWMA_TWO, pwmValue);

  // Motor B2 - PARADO
  digitalWrite(BIN1_TWO, LOW);
  digitalWrite(BIN2_TWO, LOW);
  analogWrite(PWMB_TWO, 0);
}

void moveRightForward() {
  // Motor A1 - ADELANTE
  digitalWrite(AIN1_ONE, LOW);
  digitalWrite(AIN2_ONE, LOW);
  analogWrite(PWMA_ONE, pwmValue);

  // Motor B1 - PARADO
  digitalWrite(BIN1_ONE, HIGH);
  digitalWrite(BIN2_ONE, LOW);
  analogWrite(PWMB_ONE, 0);

  // Motor A2 - PARADO
  digitalWrite(AIN1_TWO, LOW);
  digitalWrite(AIN2_TWO, LOW);
  analogWrite(PWMA_TWO, 0);

  // Motor B2 - ADELANTE
  digitalWrite(BIN1_TWO, LOW);
  digitalWrite(BIN2_TWO, HIGH);
  analogWrite(PWMB_TWO, pwmValue);
}

void moveLeftBackward() {
  // Motor A1 - ATRÁS
  digitalWrite(AIN1_ONE, LOW);
  digitalWrite(AIN2_ONE, LOW);
  analogWrite(PWMA_ONE, pwmValue);

  // Motor B1 - PARADO
  digitalWrite(BIN1_ONE, LOW);
  digitalWrite(BIN2_ONE, HIGH);
  analogWrite(PWMB_ONE, 0);

  // Motor A2 - PARADO
  digitalWrite(AIN1_TWO, LOW);
  digitalWrite(AIN2_TWO, LOW);
  analogWrite(PWMA_TWO, 0);

  // Motor B2 - ATRÁS
  digitalWrite(BIN1_TWO, HIGH);
  digitalWrite(BIN2_TWO, LOW);
  analogWrite(PWMB_TWO, pwmValue);
}

void moveRightBackward() {
  // Motor A1 - PARADO
  digitalWrite(AIN1_ONE, HIGH);
  digitalWrite(AIN2_ONE, LOW);
  analogWrite(PWMA_ONE, 0);

  // Motor B1 - ATRÁS
  digitalWrite(BIN1_ONE, LOW);
  digitalWrite(BIN2_ONE, LOW);
  analogWrite(PWMB_ONE, pwmValue);

  // Motor A2 - ATRÁS
  digitalWrite(AIN1_TWO, LOW);
  digitalWrite(AIN2_TWO, HIGH);
  analogWrite(PWMA_TWO, pwmValue);

  // Motor B2 - PARADO
  digitalWrite(BIN1_TWO, LOW);
  digitalWrite(BIN2_TWO, LOW);
  analogWrite(PWMB_TWO, 0);
}

void stopAllMotors() {
  // Detener todos los motores inmediatamente
  digitalWrite(AIN1_ONE, LOW);
  digitalWrite(AIN2_ONE, LOW);
  digitalWrite(BIN1_ONE, LOW);
  digitalWrite(BIN2_ONE, LOW);
  digitalWrite(AIN1_TWO, LOW);
  digitalWrite(AIN2_TWO, LOW);
  digitalWrite(BIN1_TWO, LOW);
  digitalWrite(BIN2_TWO, LOW);

  analogWrite(PWMA_ONE, 0);
  analogWrite(PWMB_ONE, 0);
  analogWrite(PWMA_TWO, 0);
  analogWrite(PWMB_TWO, 0);
}

// =================== CONTROL DE VELOCIDAD ===================
void increasePWM() {
  if (pwmValue < 255) {
    pwmValue += 25;
    if (pwmValue > 255) pwmValue = 255;
    SerialBT.println("PWM:" + String(pwmValue));
  }
}

void decreasePWM() {
  if (pwmValue > 0) {
    pwmValue -= 25;
    if (pwmValue < 0) pwmValue = 0;
    SerialBT.println("PWM:" + String(pwmValue));
  }
}

// =================== CONTROL DE LEDS ===================
void toggleDirectionalRight() {
  if (!ledsOn) {
    digitalWrite(LEDFD, HIGH);
    ledFDActive = true;
    ledFDTimer = millis();
    SerialBT.println("LED_R:ON");
  }
}

void toggleDirectionalLeft() {
  if (!ledsOn) {
    digitalWrite(LEDFI, HIGH);
    ledFIActive = true;
    ledFITimer = millis();
    SerialBT.println("LED_L:ON");
  }
}

void toggleBothLEDs() {
  ledsOn = !ledsOn;
  if (ledsOn) {
    digitalWrite(LEDFD, HIGH);
    digitalWrite(LEDFI, HIGH);
    ledFDActive = false;
    ledFIActive = false;
    SerialBT.println("LEDS:ON");
  } else {
    digitalWrite(LEDFD, LOW);
    digitalWrite(LEDFI, LOW);
    SerialBT.println("LEDS:OFF");
  }
}

void handleDirectionalLEDs() {
  unsigned long currentTime = millis();
  
  if (!ledsOn) {
    if (ledFDActive && currentTime - ledFDTimer >= LED_DURATION) {
      digitalWrite(LEDFD, LOW);
      ledFDActive = false;
    }
    
    if (ledFIActive && currentTime - ledFITimer >= LED_DURATION) {
      digitalWrite(LEDFI, LOW);
      ledFIActive = false;
    }
  }
}

void handleStatusLED() {
  if (!motorMoving && SerialBT.hasClient()) {
    digitalWrite(LEDRED, HIGH);
  } else if (SerialBT.hasClient()) {
    digitalWrite(LEDRED, LOW);
  } else {
    digitalWrite(LEDRED, HIGH);
  }
}

// =================== MONITOREO Y SEGURIDAD ===================
void checkMotorTimeout() {
  if (motorMoving && lastCommandTime > 0 && 
      millis() - lastCommandTime > STOP_TIMEOUT) {
    stopAllMotors();
    motorMoving = false;
  }
}