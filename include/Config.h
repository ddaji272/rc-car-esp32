#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// Pinout chuẩn S3 (ADC1)
#define THROTTLE_PIN 4
#define STEERING_PIN 5
#define BTN_AUTO_PIN 6
#define BTN_SPEED_PIN 7

// Thông số Joystick
const int THROTTLE_CENTER = 1890;
const int STEERING_CENTER = 1890;
const int DEADZONE = 120;

// MAC Address xe
const uint8_t RECEIVER_MAC[] = {0x68, 0xFE, 0x71, 0x16, 0xAA, 0x48};

#endif