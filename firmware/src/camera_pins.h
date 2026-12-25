// =============================================================================
//  camera_pins.h — brochage caméra OV2640 pour Freenove ESP32-S3-WROOM CAM
// =============================================================================
//  Si tu changes de carte, remplace ces valeurs par le brochage caméra de
//  ta carte (voir l'exemple CameraWebServer du core ESP32 : board_config.h).
// =============================================================================
#pragma once

#define CAM_PIN_PWDN    -1
#define CAM_PIN_RESET   -1
#define CAM_PIN_XCLK    15
#define CAM_PIN_SIOD     4   // SDA caméra
#define CAM_PIN_SIOC     5   // SCL caméra

#define CAM_PIN_D7      16
#define CAM_PIN_D6      17
#define CAM_PIN_D5      18
#define CAM_PIN_D4      12
#define CAM_PIN_D3      10
#define CAM_PIN_D2       8
#define CAM_PIN_D1       9
#define CAM_PIN_D0      11
#define CAM_PIN_VSYNC    6
#define CAM_PIN_HREF     7
#define CAM_PIN_PCLK    13
