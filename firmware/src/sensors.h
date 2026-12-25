// =============================================================================
//  sensors.h — capteur à ultrasons US-016 + mesure de la batterie
// =============================================================================
#pragma once
#include <Arduino.h>
#include "config.h"

namespace Sensors {

  inline void begin() {
    pinMode(PIN_US_TRIG, OUTPUT);
    pinMode(PIN_US_ECHO, INPUT);
    digitalWrite(PIN_US_TRIG, LOW);
    analogReadResolution(12);               // ADC 0..4095 sur ESP32-S3
  }

  // Distance en cm (mode écho). Renvoie -1 si pas d'écho (hors portée).
  inline float distanceCm() {
    digitalWrite(PIN_US_TRIG, LOW);  delayMicroseconds(3);
    digitalWrite(PIN_US_TRIG, HIGH); delayMicroseconds(10);
    digitalWrite(PIN_US_TRIG, LOW);
    unsigned long us = pulseIn(PIN_US_ECHO, HIGH, US_TIMEOUT_US);
    if (us == 0) return -1.0f;
    return us / 58.0f;                       // 58 µs/cm (aller-retour son)
  }

  // Médiane de 3 mesures : filtre les échos parasites.
  inline float distanceFiltered() {
    float a = distanceCm(); delay(8);
    float b = distanceCm(); delay(8);
    float c = distanceCm();
    // tri simple de 3 valeurs -> b = médiane
    if (a > b) { float t=a; a=b; b=t; }
    if (b > c) { float t=b; b=c; c=t; }
    if (a > b) { float t=a; a=b; b=t; }
    return b;
  }

  // Tension batterie estimée (V) via le pont diviseur.
  inline float batteryVolts() {
    float v = analogReadMilliVolts(PIN_BAT_ADC) / 1000.0f;  // calibré d'usine
    return v * BAT_DIVIDER;
  }

  // Niveau batterie 0..100 %.
  inline int batteryPercent() {
    float v = batteryVolts();
    int p = (int)((v - BAT_LOW_V) / (BAT_FULL_V - BAT_LOW_V) * 100.0f);
    return constrain(p, 0, 100);
  }
}
