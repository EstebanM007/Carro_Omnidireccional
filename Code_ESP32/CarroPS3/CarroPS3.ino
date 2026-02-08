#include <Ps3Controller.h>

// Modulo 1 TB6612FNG
#define PWMA_ONE 5
#define AIN2_ONE 18
#define AIN1_ONE 19
// #define STBY 5V
#define BIN1_ONE 21
#define BIN2_ONE 22
#define PWMB_ONE 23

// Modulo 2 TB6612FNG
#define PWMA_TWO 32
#define AIN2_TWO 25
#define AIN1_TWO 26
// #define STBY 5V
#define BIN1_TWO 27
#define BIN2_TWO 14
#define PWMB_TWO 13

// LED's Delanteros
#define LEDFD 17
#define LEDFI 16

// LED's Traseros
#define LEDRED 2

/*
// Ultrasonido Delantero
#define TRIG_ONE 4  // Pin para sensor exp (Servo)
#define ECHO_ONE 35
// Ultrasonido Trasero
#define TRIG_TWO 33 // Pin para sensor exp (Servo)
#define ECHO_TWO 34
*/

// Variables globales
int pwmValue = 100;  // Valor PWM inicial (0-255)
bool ledsOn = false; // Estado de los LEDs principales
unsigned long ledTimer = 0; // Timer para direccionales
bool ledFDActive = false;
bool ledFIActive = false;
bool carMoving = false; // Estado del movimiento del carro

// Variables para controlar el estado de los motores
bool motorMoving = false;

void setup() {
    Serial.begin(115200);
    
    // Configurar pines como salidas
    // Modulo 1
    pinMode(PWMA_ONE, OUTPUT);
    pinMode(AIN1_ONE, OUTPUT);
    pinMode(AIN2_ONE, OUTPUT);
    pinMode(BIN1_ONE, OUTPUT);
    pinMode(BIN2_ONE, OUTPUT);
    pinMode(PWMB_ONE, OUTPUT);
    
    // Modulo 2
    pinMode(PWMA_TWO, OUTPUT);
    pinMode(AIN1_TWO, OUTPUT);
    pinMode(AIN2_TWO, OUTPUT);
    pinMode(BIN1_TWO, OUTPUT);
    pinMode(BIN2_TWO, OUTPUT);
    pinMode(PWMB_TWO, OUTPUT);
    
    // LEDs
    pinMode(LEDFD, OUTPUT);
    pinMode(LEDFI, OUTPUT);
    pinMode(LEDRED, OUTPUT);
    
    // Inicializar todos los pines en LOW
    stopAllMotors();
    digitalWrite(LEDFD, LOW);
    digitalWrite(LEDFI, LOW);
    digitalWrite(LEDRED, HIGH); // LED rojo encendido al inicio (carro quieto)
    
    // Configurar PWM
    analogWrite(PWMA_ONE, 0);
    analogWrite(PWMB_ONE, 0);
    analogWrite(PWMA_TWO, 0);
    analogWrite(PWMB_TWO, 0);
    
    Ps3.attach(notify);
    Ps3.attachOnConnect(onConnect);
    Ps3.begin("ac:12:03:2e:50:e4");
    
    Serial.println("Ready.");
}

void loop() {
    if (!Ps3.isConnected())
        return;
    
    // Gestionar timer de LEDs direccionales
    if (!ledsOn && (ledFDActive || ledFIActive) && (millis() - ledTimer > 3000)) {
        if (ledFDActive) {
            digitalWrite(LEDFD, LOW);
            ledFDActive = false;
            Serial.println("Right turn signal OFF");
        }
        if (ledFIActive) {
            digitalWrite(LEDFI, LOW);
            ledFIActive = false;
            Serial.println("Left turn signal OFF");
        }
    }
    
    // Control del LED rojo cuando el carro está quieto
    if (!motorMoving) {
        digitalWrite(LEDRED, HIGH);
    } else {
        digitalWrite(LEDRED, LOW);
    }
    
    delay(50); // Pequeño delay para estabilidad
}

void notify() {
    motorMoving = false; // Reset del estado de movimiento
    
    // Control de movimiento con crucetas (D-pad)
    if (Ps3.data.button.up) {
        moveForward();
        motorMoving = true;
        Serial.println("Moving Forward");
    }
    else if (Ps3.data.button.down) {
        moveBackward();
        motorMoving = true;
        Serial.println("Moving Backward");
    }
    else if (Ps3.data.button.left) {
        moveLeft();
        motorMoving = true;
        Serial.println("Moving Left");
    }
    else if (Ps3.data.button.right) {
        moveRight();
        motorMoving = true;
        Serial.println("Moving Right");
    }
    else {
        stopAllMotors();
        Serial.println("Motors Stopped");
    }
    
    // Control de PWM
    if (Ps3.event.button_down.circle) {
        increasePWM();
    }
    if (Ps3.event.button_down.square) {
        decreasePWM();
    }
    
    // Control de LEDs direccionales
    if (Ps3.event.button_down.r1) {
        if (!ledsOn) { // Solo si los LEDs principales no están encendidos
            digitalWrite(LEDFD, HIGH);
            ledFDActive = true;
            ledTimer = millis();
            Serial.println("Right turn signal ON");
        }
    }
    
    if (Ps3.event.button_down.l1) {
        if (!ledsOn) { // Solo si los LEDs principales no están encendidos
            digitalWrite(LEDFI, HIGH);
            ledFIActive = true;
            ledTimer = millis();
            Serial.println("Left turn signal ON");
        }
    }
    
    // Control de LEDs principales con triángulo
    if (Ps3.event.button_down.triangle) {
        ledsOn = !ledsOn;
        if (ledsOn) {
            digitalWrite(LEDFD, HIGH);
            digitalWrite(LEDFI, HIGH);
            ledFDActive = false; // Desactivar timer de direccionales
            ledFIActive = false;
            Serial.println("Main LEDs ON");
        } else {
            digitalWrite(LEDFD, LOW);
            digitalWrite(LEDFI, LOW);
            Serial.println("Main LEDs OFF");
        }
    }
}

void onConnect() {
    Serial.println("PS3 Controller Connected.");
}

// Funciones de movimiento para llantas omnidireccionales
void movingRight() {
    // Motor A1 (frontal izquierdo)
    digitalWrite(AIN1_ONE, HIGH);
    digitalWrite(AIN2_ONE, LOW);
    analogWrite(PWMA_ONE, pwmValue);
    
    // Motor B1 (frontal derecho)
    digitalWrite(BIN1_ONE, HIGH);
    digitalWrite(BIN2_ONE, LOW);
    analogWrite(PWMB_ONE, pwmValue);
    
    // Motor A2 (trasero izquierdo)
    digitalWrite(AIN1_TWO, HIGH);
    digitalWrite(AIN2_TWO, LOW);
    analogWrite(PWMA_TWO, pwmValue);
    
    // Motor B2 (trasero derecho)
    digitalWrite(BIN1_TWO, HIGH);
    digitalWrite(BIN2_TWO, LOW);
    analogWrite(PWMB_TWO, pwmValue);
}

void movingLeft() {
    // Motor A1 (frontal izquierdo)
    digitalWrite(AIN1_ONE, LOW);
    digitalWrite(AIN2_ONE, HIGH);
    analogWrite(PWMA_ONE, pwmValue);
    
    // Motor B1 (frontal derecho)
    digitalWrite(BIN1_ONE, LOW);
    digitalWrite(BIN2_ONE, HIGH);
    analogWrite(PWMB_ONE, pwmValue);
    
    // Motor A2 (trasero izquierdo)
    digitalWrite(AIN1_TWO, LOW);
    digitalWrite(AIN2_TWO, HIGH);
    analogWrite(PWMA_TWO, pwmValue);
    
    // Motor B2 (trasero derecho)
    digitalWrite(BIN1_TWO, LOW);
    digitalWrite(BIN2_TWO, HIGH);
    analogWrite(PWMB_TWO, pwmValue);
}

void moveLeftForward() {
    // Motor A1 (frontal izquierdo)
    digitalWrite(AIN1_ONE, LOW);
    digitalWrite(AIN2_ONE, LOW);
    analogWrite(PWMA_ONE, pwmValue);
    
    // Motor B1 (frontal derecho)
    digitalWrite(BIN1_ONE, HIGH);
    digitalWrite(BIN2_ONE, LOW);
    analogWrite(PWMB_ONE, pwmValue);
    
    // Motor A2 (trasero izquierdo)
    digitalWrite(AIN1_TWO, HIGH);
    digitalWrite(AIN2_TWO, LOW);
    analogWrite(PWMA_TWO, pwmValue);
    
    // Motor B2 (trasero derecho)
    digitalWrite(BIN1_TWO, LOW);
    digitalWrite(BIN2_TWO, LOW);
    analogWrite(PWMB_TWO, pwmValue);
}

void moveRightForward() {
    // Motor A1 (frontal izquierdo)
    digitalWrite(AIN1_ONE, LOW);
    digitalWrite(AIN2_ONE, HIGH);
    analogWrite(PWMA_ONE, pwmValue);
    
    // Motor B1 (frontal derecho)
    digitalWrite(BIN1_ONE, LOW);
    digitalWrite(BIN2_ONE, LOW);
    analogWrite(PWMB_ONE, pwmValue);
    
    // Motor A2 (trasero izquierdo)
    digitalWrite(AIN1_TWO, LOW);
    digitalWrite(AIN2_TWO, LOW);
    analogWrite(PWMA_TWO, pwmValue);
    
    // Motor B2 (trasero derecho)
    digitalWrite(BIN1_TWO, LOW);
    digitalWrite(BIN2_TWO, HIGH);
    analogWrite(PWMB_TWO, pwmValue);
}

void moveLeftBackward() {
    // Motor A1 (frontal izquierdo)
    digitalWrite(AIN1_ONE, HIGH);
    digitalWrite(AIN2_ONE, LOW);
    analogWrite(PWMA_ONE, pwmValue);
    
    // Motor B1 (frontal derecho)
    digitalWrite(BIN1_ONE, LOW);
    digitalWrite(BIN2_ONE, LOW);
    analogWrite(PWMB_ONE, pwmValue);
    
    // Motor A2 (trasero izquierdo)
    digitalWrite(AIN1_TWO, LOW);
    digitalWrite(AIN2_TWO, LOW);
    analogWrite(PWMA_TWO, pwmValue);
    
    // Motor B2 (trasero derecho)
    digitalWrite(BIN1_TWO, HIGH);
    digitalWrite(BIN2_TWO, LOW);
    analogWrite(PWMB_TWO, pwmValue);
}

void moveRightBackward() {
    // Motor A1 (frontal izquierdo)
    digitalWrite(AIN1_ONE, LOW);
    digitalWrite(AIN2_ONE, LOW);
    analogWrite(PWMA_ONE, pwmValue);
    
    // Motor B1 (frontal derecho)
    digitalWrite(BIN1_ONE, LOW);
    digitalWrite(BIN2_ONE, HIGH);
    analogWrite(PWMB_ONE, pwmValue);
    
    // Motor A2 (trasero izquierdo)
    digitalWrite(AIN1_TWO, LOW);
    digitalWrite(AIN2_TWO, HIGH);
    analogWrite(PWMA_TWO, pwmValue);
    
    // Motor B2 (trasero derecho)
    digitalWrite(BIN1_TWO, LOW);
    digitalWrite(BIN2_TWO, LOW);
    analogWrite(PWMB_TWO, pwmValue);
}




// Funciones de movimiento para llantas omnidireccionales
void moveForward() {
    // Todos los motores hacia adelante
    // Motor A1 (frontal izquierdo)
    digitalWrite(AIN1_ONE, LOW);
    digitalWrite(AIN2_ONE, HIGH);
    analogWrite(PWMA_ONE, pwmValue);
    
    // Motor B1 (frontal derecho)
    digitalWrite(BIN1_ONE, HIGH);
    digitalWrite(BIN2_ONE, LOW);
    analogWrite(PWMB_ONE, pwmValue);
    
    // Motor A2 (trasero izquierdo)
    digitalWrite(AIN1_TWO, HIGH);
    digitalWrite(AIN2_TWO, LOW);
    analogWrite(PWMA_TWO, pwmValue);
    
    // Motor B2 (trasero derecho)
    digitalWrite(BIN1_TWO, LOW);
    digitalWrite(BIN2_TWO, HIGH);
    analogWrite(PWMB_TWO, pwmValue);
}

void moveBackward() {
    // Todos los motores hacia atrás
    // Motor A1 (frontal izquierdo)
    digitalWrite(AIN1_ONE, HIGH);
    digitalWrite(AIN2_ONE, LOW);
    analogWrite(PWMA_ONE, pwmValue);
    
    // Motor B1 (frontal derecho)
    digitalWrite(BIN1_ONE, LOW);
    digitalWrite(BIN2_ONE, HIGH);
    analogWrite(PWMB_ONE, pwmValue);
    
    // Motor A2 (trasero izquierdo)
    digitalWrite(AIN1_TWO, LOW);
    digitalWrite(AIN2_TWO, HIGH);
    analogWrite(PWMA_TWO, pwmValue);
    
    // Motor B2 (trasero derecho)
    digitalWrite(BIN1_TWO, HIGH);
    digitalWrite(BIN2_TWO, LOW);
    analogWrite(PWMB_TWO, pwmValue);
}

void moveLeft() {
    // Movimiento lateral izquierdo para ruedas omnidireccionales
    // Motor A1 (frontal izquierdo) - hacia atrás
    digitalWrite(AIN1_ONE, LOW);
    digitalWrite(AIN2_ONE, HIGH);
    analogWrite(PWMA_ONE, pwmValue);
    
    // Motor B1 (frontal derecho) - hacia adelante
    digitalWrite(BIN1_ONE, LOW);
    digitalWrite(BIN2_ONE, HIGH);
    analogWrite(PWMB_ONE, pwmValue);
    
    // Motor A2 (trasero izquierdo) - hacia adelante
    digitalWrite(AIN1_TWO, LOW);
    digitalWrite(AIN2_TWO, HIGH);
    analogWrite(PWMA_TWO, pwmValue);
    
    // Motor B2 (trasero derecho) - hacia atrás
    digitalWrite(BIN1_TWO, LOW);
    digitalWrite(BIN2_TWO, HIGH);
    analogWrite(PWMB_TWO, pwmValue);
}

void moveRight() {
    // Movimiento lateral derecho para ruedas omnidireccionales
    // Motor A1 (frontal izquierdo) - hacia adelante
    digitalWrite(AIN1_ONE, HIGH);
    digitalWrite(AIN2_ONE, LOW);
    analogWrite(PWMA_ONE, pwmValue);
    
    // Motor B1 (frontal derecho) - hacia atrás
    digitalWrite(BIN1_ONE, HIGH);
    digitalWrite(BIN2_ONE, LOW);
    analogWrite(PWMB_ONE, pwmValue);
    
    // Motor A2 (trasero izquierdo) - hacia atrás
    digitalWrite(AIN1_TWO, HIGH);
    digitalWrite(AIN2_TWO, LOW);
    analogWrite(PWMA_TWO, pwmValue);
    
    // Motor B2 (trasero derecho) - hacia adelante
    digitalWrite(BIN1_TWO, HIGH);
    digitalWrite(BIN2_TWO, LOW);
    analogWrite(PWMB_TWO, pwmValue);
}

void stopAllMotors() {
    // Detener todos los motores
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

void increasePWM() {
    if (pwmValue < 255) {
        pwmValue += 25;
        if (pwmValue > 255) pwmValue = 255;
        Serial.print("PWM increased to: ");
        Serial.println(pwmValue);
    }
}

void decreasePWM() {
    if (pwmValue > 0) {
        pwmValue -= 25;
        if (pwmValue < 0) pwmValue = 0;
        Serial.print("PWM decreased to: ");
        Serial.println(pwmValue);
    }
}