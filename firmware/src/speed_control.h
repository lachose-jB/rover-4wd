// =============================================================================
//  speed_control.h — régulation de vitesse PID (boucle fermée) sur encodeurs
// -----------------------------------------------------------------------------
//  Une boucle PI(+D) + anticipation (feed-forward) par côté. La consigne de
//  vitesse (impulsions/s) est déduite du curseur (0..255). Les deux côtés
//  visant la même consigne, le rover roule droit malgré les écarts moteurs.
//
//  Réglage (config.h) : commencer par REG_KI=0 et monter REG_FF jusqu'à ce que
//  la vitesse à vide soit à peu près bonne ; puis monter REG_KP (réaction),
//  enfin REG_KI (annule l'erreur résiduelle). REG_KD en dernier si oscillations.
// =============================================================================
#pragma once
#include <Arduino.h>
#include "config.h"

class SpeedControl {
public:
  void begin() { _on = REG_ENABLED_DEFAULT; reset(); }
  void setEnabled(bool e) { if (e != _on) reset(); _on = e; }
  bool enabled() const { return _on; }
  void reset() { _iL = _iR = 0; _eL = _eR = 0; }

  // targetSpeed : 0..255 (curseur). Renvoie les PWM gauche/droite à appliquer.
  void compute(uint8_t targetSpeed, float ppsL, float ppsR,
               float dt, uint8_t& pwmL, uint8_t& pwmR) {
    if (targetSpeed == 0 || dt <= 0) { reset(); pwmL = pwmR = 0; return; }
    float tgt = (targetSpeed / 255.0f) * REG_TARGET_MAX_PPS;  // consigne pps
    pwmL = loop(tgt, ppsL, _iL, _eL, dt);
    pwmR = loop(tgt, ppsR, _iR, _eR, dt);
  }

  // Diagnostic (pour la télémétrie éventuelle)
  float targetPps(uint8_t speed) const { return (speed/255.0f)*REG_TARGET_MAX_PPS; }

private:
  uint8_t loop(float tgt, float meas, float& integ, float& ePrev, float dt) {
    float e = tgt - meas;
    integ += e * dt;
    integ = constrain(integ, -REG_I_CLAMP, REG_I_CLAMP);   // anti-windup
    float deriv = (e - ePrev) / dt;
    ePrev = e;
    float ff = (tgt / REG_TARGET_MAX_PPS) * 255.0f * REG_FF; // anticipation
    float u  = ff + REG_KP * e + REG_KI * integ + REG_KD * deriv;
    return (uint8_t)constrain(u, (float)MOTOR_SPEED_MIN, 255.0f);
  }

  bool  _on = false;
  float _iL = 0, _iR = 0, _eL = 0, _eR = 0;
};
