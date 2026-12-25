// =============================================================================
//  motors.h — pilotage des 4 moteurs via L298N (2 côtés) en PWM LEDC
// =============================================================================
//  Câblage : les 2 moteurs gauches sur le canal A (ENA/IN1/IN2),
//            les 2 moteurs droits  sur le canal B (ENB/IN3/IN4).
//  Direction "tank" : avancer = 2 côtés en avant ; tourner sur place = côtés
//  opposés (rotation 360°).
// =============================================================================
#pragma once
#include <Arduino.h>
#include "config.h"

class Motors {
public:
  void begin() {
    pinMode(PIN_MOT_IN1, OUTPUT); pinMode(PIN_MOT_IN2, OUTPUT);
    pinMode(PIN_MOT_IN3, OUTPUT); pinMode(PIN_MOT_IN4, OUTPUT);
    // API LEDC v3 (Arduino-ESP32 3.x) : attache la broche à une fréquence/résolution
    ledcAttach(PIN_MOT_ENA, MOTOR_PWM_FREQ, MOTOR_PWM_BITS);
    ledcAttach(PIN_MOT_ENB, MOTOR_PWM_FREQ, MOTOR_PWM_BITS);
    stop();
  }

  // vitesse 0..255 ; dir : 'F','B','L','R','S' (stop)
  void drive(char dir, uint8_t speed) {
    if (speed && speed < MOTOR_SPEED_MIN) speed = MOTOR_SPEED_MIN;
    switch (dir) {
      case 'F': side(true,  true,  speed); side(false, true,  speed); break; // avant
      case 'B': side(true,  false, speed); side(false, false, speed); break; // arrière
      case 'L': side(true,  false, speed); side(false, true,  speed); break; // pivote gauche
      case 'R': side(true,  true,  speed); side(false, false, speed); break; // pivote droite
      default : stop(); break;
    }
    _speed = speed; _dir = dir;
  }

  // Comme drive(), mais avec un PWM distinct par côté (utilisé par le PID).
  void driveSides(char dir, uint8_t pwmL, uint8_t pwmR) {
    switch (dir) {
      case 'F': side(true,  true,  pwmL); side(false, true,  pwmR); break;
      case 'B': side(true,  false, pwmL); side(false, false, pwmR); break;
      case 'L': side(true,  false, pwmL); side(false, true,  pwmR); break;
      case 'R': side(true,  true,  pwmL); side(false, false, pwmR); break;
      default : stop(); return;
    }
    _dir = dir; _speed = max(pwmL, pwmR);
  }

  void stop() {
    digitalWrite(PIN_MOT_IN1, LOW); digitalWrite(PIN_MOT_IN2, LOW);
    digitalWrite(PIN_MOT_IN3, LOW); digitalWrite(PIN_MOT_IN4, LOW);
    ledcWrite(PIN_MOT_ENA, 0); ledcWrite(PIN_MOT_ENB, 0);
    _speed = 0; _dir = 'S';
  }

  char lastDir()   const { return _dir; }
  uint8_t lastSpeed() const { return _speed; }

private:
  // gauche=true -> canal A ; forward=sens ; speed=PWM
  void side(bool gauche, bool forward, uint8_t speed) {
    uint8_t in1 = gauche ? PIN_MOT_IN1 : PIN_MOT_IN3;
    uint8_t in2 = gauche ? PIN_MOT_IN2 : PIN_MOT_IN4;
    uint8_t en  = gauche ? PIN_MOT_ENA : PIN_MOT_ENB;
    digitalWrite(in1, forward ? HIGH : LOW);
    digitalWrite(in2, forward ? LOW  : HIGH);
    ledcWrite(en, speed);
  }
  char _dir = 'S';
  uint8_t _speed = 0;
};
