// =============================================================================
//  encoders.h — disques codeurs des moteurs TT (1 voie par côté)
// -----------------------------------------------------------------------------
//  Compte les impulsions par interruption, puis estime la vitesse (impulsions/s
//  et tr/min) à chaque appel de update(). Mono-voie = vitesse seule (le sens
//  vient de la commande moteur). Pour une vraie régulation (PID) voir le README.
// =============================================================================
#pragma once
#include <Arduino.h>
#include "config.h"

namespace EncoderImpl {
  volatile uint32_t countL = 0, countR = 0;
  void IRAM_ATTR isrL() { countL++; }
  void IRAM_ATTR isrR() { countR++; }
}

class Encoders {
public:
  void begin() {
    pinMode(PIN_ENC_LEFT,  INPUT_PULLUP);
    pinMode(PIN_ENC_RIGHT, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(PIN_ENC_LEFT),  EncoderImpl::isrL, RISING);
    attachInterrupt(digitalPinToInterrupt(PIN_ENC_RIGHT), EncoderImpl::isrR, RISING);
    _lastMs = millis();
  }

  // À appeler périodiquement (ex. toutes les 100 ms).
  void update() {
    uint32_t now = millis();
    uint32_t dt  = now - _lastMs;
    if (dt == 0) return;
    noInterrupts();
    uint32_t cl = EncoderImpl::countL, cr = EncoderImpl::countR;
    interrupts();
    uint32_t dl = cl - _prevL, dr = cr - _prevR;
    _ppsL = dl * 1000.0f / dt;          // impulsions/seconde
    _ppsR = dr * 1000.0f / dt;
    _prevL = cl; _prevR = cr; _lastMs = now;
  }

  float ppsLeft()  const { return _ppsL; }
  float ppsRight() const { return _ppsR; }
  int   rpmLeft()  const { return (int)(_ppsL * 60.0f / ENC_PULSES_PER_REV); }
  int   rpmRight() const { return (int)(_ppsR * 60.0f / ENC_PULSES_PER_REV); }
  uint32_t totalLeft()  const { return EncoderImpl::countL; }
  uint32_t totalRight() const { return EncoderImpl::countR; }

private:
  uint32_t _prevL = 0, _prevR = 0, _lastMs = 0;
  float _ppsL = 0, _ppsR = 0;
};
