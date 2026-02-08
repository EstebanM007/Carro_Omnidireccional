#include "BluetoothSerial.h"

// Configuración Bluetooth
BluetoothSerial SerialBT;
String MACadd = "a8:42:e3:8f:ad:22"; // MAC del ESP32 Esclavo
uint8_t address[6] = {0xA8, 0x42, 0xE3, 0x8F, 0xAD, 0x22};

// Pin del LED integrado
const int LED_PIN = 2;

// Variables para control
bool connected = false;

void setup() {
  Serial.begin(115200);
  
  // Configurar LED
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  
  // Inicializar Bluetooth
  SerialBT.begin("ESP32-Master", true); 
  Serial.println("=== ESP32 MAESTRO INICIADO ===");
  Serial.println("Intentando conectar al esclavo...");
  
  // Conectar al dispositivo esclavo
  connected = SerialBT.connect(address);
  
  if(connected) {
    Serial.println("✓ CONECTADO AL ESCLAVO EXITOSAMENTE!");
    Serial.println("Escribe un mensaje y presiona ENTER para enviarlo:");
    Serial.println("----------------------------------------");
    
    // Parpadear LED para indicar conexión exitosa
    for(int i = 0; i < 3; i++) {
      digitalWrite(LED_PIN, HIGH);
      delay(200);
      digitalWrite(LED_PIN, LOW);
      delay(200);
    }
  } else {
    Serial.println("✗ ERROR: No se pudo conectar al esclavo");
    Serial.println("Verifica que el ESP32 esclavo esté encendido y disponible");
  }
}

void loop() {
  // RECIBIR: Leer datos del esclavo por Bluetooth
  if (SerialBT.available()) {
    String receivedMessage = SerialBT.readString();
    receivedMessage.trim();
    
    // Encender LED cuando recibe un mensaje
    digitalWrite(LED_PIN, HIGH);
    delay(300);
    digitalWrite(LED_PIN, LOW);
    
    // Mostrar mensaje recibido en Serial Monitor
    Serial.println("📥 RECIBIDO DEL ESCLAVO: " + receivedMessage);
  }
  
  // ENVIAR: Leer datos del Serial Monitor para enviar al esclavo
  if (Serial.available()) {
    String messageToSend = Serial.readString();
    messageToSend.trim();
    
    if(connected && SerialBT.connected()) {
      // Enviar mensaje al esclavo
      SerialBT.println(messageToSend);
      Serial.println("📤 ENVIADO AL ESCLAVO: " + messageToSend);
      
      // Parpadear LED al enviar
      digitalWrite(LED_PIN, HIGH);
      delay(100);
      digitalWrite(LED_PIN, LOW);
      delay(100);
      digitalWrite(LED_PIN, HIGH);
      delay(100);
      digitalWrite(LED_PIN, LOW);
    } else {
      Serial.println("✗ ERROR: No hay conexión con el esclavo");
    }
  }
  
  // Verificar estado de conexión
  static unsigned long lastCheck = 0;
  if(millis() - lastCheck > 2000) { // Verificar cada 2 segundos
    if(SerialBT.connected()) {
      if(!connected) {
        connected = true;
        Serial.println("✓ Conexión restablecida con el esclavo");
      }
    } else {
      if(connected) {
        connected = false;
        Serial.println("✗ Conexión perdida. Intentando reconectar...");
        SerialBT.connect(address);
      }
    }
    lastCheck = millis();
  }
  
  delay(10);
}