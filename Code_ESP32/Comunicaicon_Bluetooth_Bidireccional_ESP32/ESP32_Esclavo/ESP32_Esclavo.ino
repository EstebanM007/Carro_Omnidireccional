#include "BluetoothSerial.h"

// Configuración Bluetooth
BluetoothSerial SerialBT;

// Pin del LED integrado
const int LED_PIN = 2;

void setup() {
  Serial.begin(115200);
  
  // Configurar LED
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  
  // Inicializar Bluetooth como esclavo
  SerialBT.begin("ESP32-Slave"); 
  Serial.println("=== ESP32 ESCLAVO INICIADO ===");
  Serial.println("MAC Address: a8:42:e3:8f:ad:22");
  Serial.println("Esperando conexión del maestro...");
  Serial.println("Una vez conectado, escribe mensajes para enviar al maestro");
  Serial.println("------------------------------------------------------");
  
  // Parpadear LED para indicar que está listo
  for(int i = 0; i < 3; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(300);
    digitalWrite(LED_PIN, LOW);
    delay(300);
  }
}

void loop() {
  // RECIBIR: Leer datos del maestro por Bluetooth
  if (SerialBT.available()) {
    String receivedMessage = SerialBT.readString();
    receivedMessage.trim();
    
    // SIEMPRE encender LED cuando recibe un comando/mensaje
    digitalWrite(LED_PIN, HIGH);
    delay(300);
    digitalWrite(LED_PIN, LOW);
    
    // Mostrar mensaje recibido en Serial Monitor
    Serial.println("📥 RECIBIDO DEL MAESTRO: " + receivedMessage);
  }
  
  // ENVIAR: Leer datos del Serial Monitor para enviar al maestro
  if (Serial.available()) {
    String messageToSend = Serial.readString();
    messageToSend.trim();
    
    if (SerialBT.hasClient()) {
      // Enviar mensaje al maestro
      SerialBT.println(messageToSend);
      Serial.println("📤 ENVIADO AL MAESTRO: " + messageToSend);
      
      // Parpadear LED al enviar
      digitalWrite(LED_PIN, HIGH);
      delay(100);
      digitalWrite(LED_PIN, LOW);
      delay(100);
      digitalWrite(LED_PIN, HIGH);
      delay(100);
      digitalWrite(LED_PIN, LOW);
    } else {
      Serial.println("✗ ERROR: No hay maestro conectado");
    }
  }
  
  // Mostrar estado de conexión
  static bool wasConnected = false;
  bool isConnected = SerialBT.hasClient();
  
  if(isConnected && !wasConnected) {
    Serial.println("✓ MAESTRO CONECTADO - Ya puedes enviar mensajes!");
    Serial.println("Escribe un mensaje y presiona ENTER:");
    
    // Parpadear LED rápidamente para indicar conexión
    for(int i = 0; i < 5; i++) {
      digitalWrite(LED_PIN, HIGH);
      delay(100);
      digitalWrite(LED_PIN, LOW);
      delay(100);
    }
    wasConnected = true;
  }
  else if(!isConnected && wasConnected) {
    Serial.println("✗ MAESTRO DESCONECTADO");
    Serial.println("Esperando nueva conexión...");
    wasConnected = false;
  }
  
  delay(10);
}