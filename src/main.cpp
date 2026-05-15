#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include "Config.h"
#include "Packet.h"

struct_message dataToSend;
esp_now_peer_info_t peerInfo;

// ==========================================
// KHAI BÁO BIẾN LƯU TRẠNG THÁI & NON-BLOCKING DEBOUNCE
// ==========================================
bool isAutoMode = false;
bool lastAutoState = HIGH;
unsigned long lastDebounceAuto = 0;

bool isFastMode = false;
bool lastSpeedState = HIGH;
unsigned long lastDebounceSpeed = 0;

#define DEBOUNCE_MS 200

// Hàm lọc nhiễu ADC
int readAveragedADC(int pin) {
  long total = 0;
  for (int i = 0; i < 7; i++) {
    total += analogRead(pin);
    delayMicroseconds(500);
  }
  return total / 7;
}

// Hàm tính %
int readPotPercent(int raw, int centerValue, bool invert = false) {
  if (abs(raw - centerValue) <= DEADZONE) return 0;
  int val = (raw > centerValue) ? map(raw, centerValue + DEADZONE, 4095, 0, 100) 
                                : map(raw, 0, centerValue - DEADZONE, -100, 0);
  val = constrain(val, -100, 100);
  return invert ? -val : val;
}

void onDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  // Ẩn cảnh báo lỗi trên Serial
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  
  pinMode(BTN_AUTO_PIN, INPUT_PULLUP);
  pinMode(BTN_SPEED_PIN, INPUT_PULLUP);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  if (esp_now_init() != ESP_OK) return;
  esp_now_register_send_cb(onDataSent);

  memcpy(peerInfo.peer_addr, RECEIVER_MAC, 6);
  peerInfo.channel = 0;  
  peerInfo.encrypt = false;
  esp_now_add_peer(&peerInfo);
}

void loop() {
  // 1. ĐỌC JOYSTICK (Lái & Ga liên tục không gián đoạn)
  dataToSend.throttle = readPotPercent(readAveragedADC(THROTTLE_PIN), THROTTLE_CENTER, false);
  dataToSend.steering = readPotPercent(readAveragedADC(STEERING_PIN), STEERING_CENTER, true);

  // 2. XỬ LÝ NÚT AUTO (Non-blocking Toggle)
  bool currentAutoState = digitalRead(BTN_AUTO_PIN);
  if (currentAutoState == LOW && lastAutoState == HIGH && millis() - lastDebounceAuto > DEBOUNCE_MS) { 
    isAutoMode = !isAutoMode;
    lastDebounceAuto = millis();
  }
  lastAutoState = currentAutoState;
  dataToSend.driveMode = isAutoMode ? 1 : 0;

  // 3. XỬ LÝ NÚT SPEED (Non-blocking Toggle)
  bool currentSpeedState = digitalRead(BTN_SPEED_PIN);
  if (currentSpeedState == LOW && lastSpeedState == HIGH && millis() - lastDebounceSpeed > DEBOUNCE_MS) { 
    isFastMode = !isFastMode;
    lastDebounceSpeed = millis();
  }
  lastSpeedState = currentSpeedState;
  dataToSend.speedMode = isFastMode ? 1 : 0;

  // ==========================================
  // ✅ 4. THÊM MẬT KHẨU BẢO MẬT VÀO GÓI TIN
  // ==========================================
  dataToSend.secretKey = 2702; 

  // 5. BẮN SÓNG ESP-NOW
  esp_now_send(RECEIVER_MAC, (uint8_t *) &dataToSend, sizeof(dataToSend));

  Serial.printf("Ga: %4d | Lái: %4d | Mode: %s | Speed: %s\n", 
                dataToSend.throttle, dataToSend.steering, 
                isAutoMode ? "AUTO" : "MANUAL",
                isFastMode ? "FAST" : "SLOW");
  
  // Vẫn giữ delay 20ms ở cuối vòng lặp để duy trì nhịp truyền 50Hz, chống ngập sóng Wi-Fi
  delay(20); 
}