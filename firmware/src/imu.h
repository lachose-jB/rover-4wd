// =============================================================================
//  imu.h — IMU Grove 6 axes (LSM6DS3) : inclinaison + détection de blocage
// =============================================================================
//  Par défaut USE_IMU=0 -> stub (le projet compile sans la lib).
//  Pour activer : installer la lib (voir platformio.ini) et passer USE_IMU=1.
// =============================================================================
#pragma once
#include <Arduino.h>
#include "config.h"

struct ImuData {
  float pitch = 0, roll = 0, heading = 0; // degrés
  float gyroZ = 0;                        // vitesse de lacet (°/s) pour l'aide au cap
  bool  tiltWarn = false;                 // inclinaison dangereuse
  bool  present  = false;
};

#if USE_IMU
#include <Wire.h>
#include "LSM6DS3.h"   // Seeed Arduino LSM6DS3

class Imu {
public:
  bool begin() {
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    _dev = new LSM6DS3(I2C_MODE, IMU_I2C_ADDR);
    _ok = (_dev->begin() == 0);
    return _ok;
  }
  ImuData read() {
    ImuData d; d.present = _ok;
    if (!_ok) return d;
    float ax = _dev->readFloatAccelX();
    float ay = _dev->readFloatAccelY();
    float az = _dev->readFloatAccelZ();
    d.pitch = atan2f(ax, sqrtf(ay*ay + az*az)) * 57.2958f;
    d.roll  = atan2f(ay, sqrtf(ax*ax + az*az)) * 57.2958f;
    d.tiltWarn = (fabsf(d.pitch) > TILT_WARN_DEG) || (fabsf(d.roll) > TILT_WARN_DEG);
    d.gyroZ = _dev->readFloatGyroZ();   // °/s (lacet) : aide au cap + cap relatif
    // heading absolu : nécessiterait un magnétomètre (absent du 6 axes) ; on
    // intègre gyroZ côté main pour un cap RELATIF.
    return d;
  }
private:
  LSM6DS3* _dev = nullptr;
  bool _ok = false;
};
#else   // ---- stub sans IMU ----
class Imu {
public:
  bool begin() { return false; }
  ImuData read() { return ImuData{}; }  // tout à zéro, present=false
};
#endif
