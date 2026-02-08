/*********
  Rui Santos
  Complete project details at https://RandomNerdTutorials.com/esp32-hc-sr04-ultrasonic-arduino/
  
  Permission is hereby granted, free of charge, to any person obtaining a copy
  of this software and associated documentation files.
  
  The above copyright notice and this permission notice shall be included in all
  copies or substantial portions of the Software.
*********/
#include <Arduino.h>

const int trigPin = 4;
const int echoPin = 35;

// Velocidad del sonido en cm/µs
#define SOUND_SPEED 0.034

void setup() {
  Serial.begin(115200);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
}

/**
 * Mide la distancia con HC-SR04 en cm y la imprime por Serial
 */
void medirYMostrarDistancia() {
  long duration;
  int distancia;

  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  duration = pulseIn(echoPin, HIGH);
  distancia = (duration * SOUND_SPEED) / 2;

  if (distancia > 0) {
    Serial.print("Distance (cm): ");
    Serial.println(distancia);
  } else {
    Serial.println("Fuera de rango");
  }
}

void loop() {
  medirYMostrarDistancia();
  delay(500);
}
