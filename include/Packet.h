#ifndef PACKET_H
#define PACKET_H

typedef struct struct_message {
  int secretKey;
  int throttle;   // -100 đến 100
  int steering;   // -100 đến 100
  int speedMode;  // 0 hoặc 1
  int driveMode;  // 0 hoặc 1
} struct_message;

#endif