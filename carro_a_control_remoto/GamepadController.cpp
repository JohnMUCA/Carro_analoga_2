#include "GamepadController.h"
#include "esp_bt_main.h"
#include "esp_bt_device.h"
#include "esp_gap_bt_api.h"

static bool lastPsButtonState = false;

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

void setGamepadLed(uint8_t r, uint8_t g, uint8_t b) {
  if (PS4.isConnected()) {
    PS4.setLed(r, g, b);
    PS4.sendToController();
  }
}

GamepadInput readGamepad() {
  GamepadInput input = {0, 0, false, false, false};

  if (!PS4.isConnected()) {
    lastPsButtonState = false;
    return input;
  }

  input.connected = true;

  // Detección de flanco de subida en el botón PS (evita rebotes al cambiar de modo)
  bool currentPsButton = PS4.PSButton();
  if (currentPsButton && !lastPsButtonState) {
    input.psButtonJustPressed = true;
  }
  lastPsButtonState = currentPsButton;

  // Botón Options o Triángulo para autocalibrar sensores desde el mando
  input.calibrateHeld = PS4.Options() || PS4.Triangle();

  // Acelerador longitudinal: R2 avanza (+), L2 retrocede (-)
  input.throttle = PS4.R2Value() - PS4.L2Value();

  // Lectura de dirección (-127 a 127) y aplicación de zona muerta
  int rawX = PS4.LStickX();
  if (abs(rawX) < STICK_DEADZONE) {
    rawX = 0;
  }

  // Escalar giro de [-127, 127] al rango PWM [-255, 255]
  input.steering = map(rawX, -127, 127, -255, 255);

  return input;
}
