#include <BLEDevice.h>
// Dirección MAC Bluetooth (ESP1CAR_Receptor): c8:2e:18:f7:94:da
// Dirección MAC Bluetooth (ESP2Emisor): a8:42:e3:8f:ad:22

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Inicializar BLE
  BLEDevice::init("ESP32_BLE");

  // Obtener dirección MAC
  String btMac = BLEDevice::getAddress().toString().c_str();
  Serial.println("Dirección MAC Bluetooth: " + btMac);
}

void loop() {
  // No es necesario repetir
}
