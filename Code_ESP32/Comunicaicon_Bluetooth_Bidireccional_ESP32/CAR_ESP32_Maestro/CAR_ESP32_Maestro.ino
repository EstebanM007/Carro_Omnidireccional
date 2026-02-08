/*
=======================================================
ESP32 MAESTRO - CONTROL CARRO OMNIDIRECCIONAL (RESPUESTA INMEDIATA)
Control bidireccional via Bluetooth con ESP32 Esclavo
CADA COMANDO SE EJECUTA INMEDIATAMENTE SIN ESPERAS
=======================================================
*/

#include "BluetoothSerial.h"

// Configuración Bluetooth
BluetoothSerial SerialBT;
String MACadd = "c8:2e:18:f7:94:da"; // MAC del ESP32 Esclavo
uint8_t address[6] = {0xC8, 0x2E, 0x18, 0xF7, 0x94, 0xDA};

// Pin del LED integrado
const int LED_PIN = 2;

// Variables de control
bool connected = false;
unsigned long lastHeartbeat = 0;
const unsigned long HEARTBEAT_INTERVAL = 10000; // 10 segundos

void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("==========================================================");
  Serial.println("           ESP32 MAESTRO - CARRO OMNIDIRECCIONAL         ");
  Serial.println("           *** MODO RESPUESTA INMEDIATA ***              ");
  Serial.println("==========================================================");
  
  // Configurar LED
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  
  // Inicializar Bluetooth
  SerialBT.begin("ESP32-Master", true); 
  Serial.println("🔄 Iniciando conexión Bluetooth...");
  
  // Intentar conectar al esclavo
  connectToSlave();
  
  // Mostrar comandos disponibles
  showCommands();
}

void loop() {
  // RECIBIR: Leer respuestas del esclavo (sin bloqueo)
  handleSlaveResponse();
  
  // ENVIAR: Procesar comandos del Serial Monitor CARÁCTER POR CARÁCTER
  handleMasterInputImmediate();
  
  // Verificar estado de conexión (cada 2 segundos)
  static unsigned long lastConnectionCheck = 0;
  if(millis() - lastConnectionCheck > 2000) {
    checkConnectionStatus();
    lastConnectionCheck = millis();
  }
  
  // Enviar heartbeat solo cuando sea necesario
  sendHeartbeat();
  
  delay(5); // Delay mínimo para máxima respuesta
}

void connectToSlave() {
  Serial.println("🔍 Buscando ESP32 Esclavo...");
  
  connected = SerialBT.connect(address);
  
  if(connected) {
    Serial.println("✅ CONECTADO AL ESCLAVO EXITOSAMENTE!");
    Serial.println("📡 Conexión Bluetooth establecida");
    
    // Confirmación rápida
    digitalWrite(LED_PIN, HIGH);
    delay(100);
    digitalWrite(LED_PIN, LOW);
    
    // Enviar comando inicial
    SerialBT.print('I');
    delay(50);
    
  } else {
    Serial.println("❌ ERROR: No se pudo conectar al esclavo");
    Serial.println("🔄 Reintentando en 2 segundos...");
    delay(2000);
    connectToSlave();
  }
}

void handleSlaveResponse() {
  if (SerialBT.available()) {
    String response = SerialBT.readString();
    response.trim();
    
    if(response.length() > 0) {
      Serial.println("📥 CARRO: " + response);
      
      // Parpadeo de confirmación
      digitalWrite(LED_PIN, HIGH);
      delay(30);
      digitalWrite(LED_PIN, LOW);
    }
  }
}

// *** FUNCIÓN CLAVE: PROCESAMIENTO INMEDIATO CARÁCTER POR CARÁCTER ***
void handleMasterInputImmediate() {
  // Leer UN SOLO CARÁCTER a la vez (no toda la cadena)
  if (Serial.available()) {
    char singleChar = Serial.read();
    
    // Ignorar caracteres de control como \r y \n
    if(singleChar == '\r' || singleChar == '\n') {
      return;
    }
    
    // Convertir a minúscula para uniformidad
    if(singleChar >= 'A' && singleChar <= 'Z') {
      singleChar = singleChar + 32; // Convertir a minúscula
    }
    
    if(connected && SerialBT.connected()) {
      
      // ENVIAR EL COMANDO INMEDIATAMENTE
      SerialBT.print(singleChar);
      
      // Mostrar comando enviado
      Serial.print("📤 ENVIADO: ");
      Serial.print(singleChar);
      Serial.print(" - ");
      showCommandDescription(singleChar);
      
      // Parpadeo de confirmación inmediato
      digitalWrite(LED_PIN, HIGH);
      delay(20);
      digitalWrite(LED_PIN, LOW);
      
    } else {
      Serial.println("❌ ERROR: No hay conexión con el carro");
      Serial.println("🔄 Intentando reconectar...");
      connectToSlave();
    }
  }
}

void showCommandDescription(char cmd) {
  switch(cmd) {
    case 'w': Serial.println("🔼 ADELANTE"); break;
    case 's': Serial.println("🔽 ATRÁS"); break;
    case 'd': Serial.println("➡️ DERECHA (LATERAL)"); break;
    case 'a': Serial.println("⬅️ IZQUIERDA (LATERAL)"); break;
    case 'h': Serial.println("🔄 ROTAR DERECHA"); break;
    case 'j': Serial.println("🔄 ROTAR IZQUIERDA"); break;
    case 'i': Serial.println("↖️ DIAGONAL ADELANTE-IZQUIERDA"); break;
    case 'o': Serial.println("↗️ DIAGONAL ADELANTE-DERECHA"); break;
    case 'k': Serial.println("↙️ DIAGONAL ATRÁS-IZQUIERDA"); break;
    case 'l': Serial.println("↘️ DIAGONAL ATRÁS-DERECHA"); break;
    case 'e': Serial.println("⚡ AUMENTAR VELOCIDAD"); break;
    case 'q': Serial.println("🔋 DISMINUIR VELOCIDAD"); break;
    case 'c': Serial.println("🚨 LED DERECHO"); break;
    case 'z': Serial.println("🚨 LED IZQUIERDO"); break;
    case 'x': Serial.println("💡 AMBOS LEDS"); break;
    case ' ': Serial.println("⏹️ DETENER"); break;
    default: Serial.println("❓ Comando no reconocido"); break;
  }
}

void checkConnectionStatus() {
  if(SerialBT.connected()) {
    if(!connected) {
      connected = true;
      Serial.println("✅ Conexión restablecida con el carro");
      SerialBT.print('I');
    }
  } else {
    if(connected) {
      connected = false;
      Serial.println("❌ Conexión perdida. Reintentando...");
      connectToSlave();
    }
  }
}

void sendHeartbeat() {
  if(connected && SerialBT.connected() && 
     millis() - lastHeartbeat > HEARTBEAT_INTERVAL) {
    
    // Heartbeat silencioso (solo para mantener conexión)
    lastHeartbeat = millis();
  }
}

void showCommands() {
  Serial.println();
  Serial.println("==========================================================");
  Serial.println("                 COMANDOS DISPONIBLES (NUEVOS)          ");
  Serial.println("==========================================================");
  Serial.println("🔼 w    : Adelante            🔽 s    : Atrás");
  Serial.println("➡️ d    : Derecha (lateral)   ⬅️ a    : Izquierda (lateral)");
  Serial.println("🔄 h    : Rotar derecha       🔄 j    : Rotar izquierda");
  Serial.println("↖️ i    : Diag. Adel-Izq.     ↗️ o    : Diag. Adel-Der.");
  Serial.println("↙️ k    : Diag. Atrás-Izq.    ↘️ l    : Diag. Atrás-Der.");
  Serial.println("⚡ e    : Aumentar velocidad   🔋 q    : Disminuir velocidad");
  Serial.println("🚨 c    : LED Derecho         🚨 z    : LED Izquierdo");
  Serial.println("💡 x    : Ambos LEDs          ⏹️ [espacio] : Detener");
  Serial.println("==========================================================");
  Serial.println("✅ MODO RESPUESTA INMEDIATA:");
  Serial.println("   Cada tecla se ejecuta AL INSTANTE (sin ENTER)");
  Serial.println("   w = un paso adelante INMEDIATO");
  Serial.println("   d = un paso derecha INMEDIATO");  
  Serial.println("   wwwwwww = 7 pasos adelante CONSECUTIVOS");
  Serial.println("==========================================================");
  Serial.println("💡 Simplemente escribe los comandos (SIN ENTER):");
}