#include "GamepadController.h"
#include "esp_bt_main.h"
#include "esp_bt_device.h"
#include "esp_gap_bt_api.h"

// Limpia dispositivos emparejados previos en NVS (evita desconexiones inmediatas)
static void removePairedDevices() {
  uint8_t pairedDeviceBtAddr[20][6];
  int count = esp_bt_gap_get_bond_device_num();
  if (count > 0) {
    if (count > 20) count = 20;
    esp_err_t tError = esp_bt_gap_get_bond_device_list(&count, pairedDeviceBtAddr);
    if (ESP_OK == tError) {
      for (int i = 0; i < count; i++) {
        esp_bt_gap_remove_bond_device(pairedDeviceBtAddr[i]);
      }
      Serial.printf("Se eliminaron %d dispositivos BT previos.\n", count);
    }
  }
}

// Callback al establecer enlace Bluetooth
static void onConnectCallback() {
  Serial.println("\n>>> Mando PS4 Conectado Exitosamente! <<<");
}

// Callback al perder enlace Bluetooth
static void onDisconnectCallback() {
  Serial.println("\n>>> Mando PS4 Desconectado <<<");
}

void initGamepad() {
  Serial.println("Iniciando servicio Bluetooth PS4...");
  PS4.attachOnConnect(onConnectCallback);
  PS4.attachOnDisconnect(onDisconnectCallback);
  PS4.begin((char*)PS4_MAC_ADDRESS);
  removePairedDevices();
  Serial.println("Esperando enlace. Enciende el control con el boton PS...");
}

GamepadInput readGamepad() {
  GamepadInput input = {0, 0, false, 0};

  if (!PS4.isConnected()) {
    return input;
  }

  input.connected = true;
  input.battery = PS4.Battery();

  // Lectura de gatillos (0 a 255)
  int r2 = PS4.R2Value();
  int l2 = PS4.L2Value();

  // Acelerador longitudinal: R2 avanza (+), L2 retrocede (-)
  input.throttle = r2 - l2;

  // Lectura de dirección (-127 a 127) y aplicación de zona muerta
  int rawX = PS4.LStickX();
  if (abs(rawX) < STICK_DEADZONE) {
    rawX = 0;
  }

  // Escalar giro de [-127, 127] al rango PWM [-255, 255]
  input.steering = map(rawX, -127, 127, -255, 255);

  return input;
}