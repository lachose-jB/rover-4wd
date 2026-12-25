# Conformité au cahier des charges — rover-4wd

Suivi point par point du cahier des charges (`/home/az3t0/Documents/robo`).
Statut : ✅ fait · ⚙️ fait, à calibrer/tester sur le rover réel · 🔩 matériel (hors code).

## 1.1 Fonctionnalités

| Exigence | Statut | Où |
|---|---|---|
| Déplacement toutes directions (avant, arrière, gauche, droite, rotation 360°) | ✅ | `motors.h` (`drive`/`driveSides`), croix dans `data/index.html` |
| Protection anti-collision (arrêt si obstacle trop proche) | ✅ | `main.cpp` `applyManual` (`OBSTACLE_STOP_CM`) |
| Mode manuel avec réglage de vitesse | ✅ | curseur `data/index.html` → `speed` |
| Mode automatique (avance, détecte, stop, recule, tourne, repart) | ✅ | `main.cpp` `applyAuto` |
| Flux vidéo en direct dans l'interface | ✅ | caméra OV2640 MJPEG :81, `<img>` dans `data/index.html` |
| Interface : vidéo, boutons direction, curseur vitesse, Auto/Manuel, arrêt d'urgence | ✅ | `data/index.html` |
| Interface : affichage distance | ✅ | télémétrie `dist`, tuile Distance |
| Interface : affichage batterie | ✅ | télémétrie `bat`/`vbat`, tuile Batterie |
| Interface : affichage orientation | ✅ | télémétrie `head` (cap relatif, gyro), tuile Orientation |
| Signalisation LEDs : mode actif | ✅ | `PIN_LED_MODE` |
| Signalisation LEDs : alerte obstacle | ✅ | `PIN_LED_OBSTACLE` (obstacle ou blocage) |

## 1.2 Options (fortement recommandées)

| Exigence | Statut | Où |
|---|---|---|
| Arrêt d'urgence — bouton interface | ✅ | `data/index.html` → `{"cmd":"estop"}` |
| Arrêt d'urgence — interrupteur physique sur la batterie | 🔩 | `hardware/README.md` (interrupteur général sur le +) |
| Failsafe : liaison perdue → arrêt ~500 ms | ✅ | `main.cpp` `FAILSAFE_MS` (liaison WebSocket) |
| Surveillance batterie + alerte batterie faible (diviseur → ADC) | ✅ | `sensors.h`, `BAT_*` dans `config.h` |
| Buzzer pour alerte obstacle / batterie faible | ✅ | `main.cpp` signalisation (obstacle, blocage, batterie) |
| IMU — inclinaison dangereuse (retournement) | ✅ | `imu.h` `tiltWarn`, arrêt dans `main.cpp` |
| IMU — détection de blocage | ✅ | `main.cpp` (encodeurs, `BLOCKED_PPS`/`BLOCKED_MS`) |
| IMU — aide au contrôle de direction | ⚙️ | `main.cpp` `applyManual` (correction `gyroZ`, `HEADING_KP`) |

## Matériel (cahier des charges)

| Élément | Statut | Note |
|---|---|---|
| Capteur ultrasons US-016 | ✅ | `TRIG`/`ECHO`, `sensors.h` |
| Pilote moteur L298N (double pont H) | ✅ | 2 côtés, `motors.h` |
| IMU 6 axes Grove (accéléro + gyro) | ⚙️ | `imu.h` (LSM6DS3, `USE_IMU`) ; activer et tester |
| 2 porte-piles 18650 | 🔩 | alimentation, `hardware/README.md` |
| Châssis 4WD, 4 moteurs TT + disques codeurs | ✅ | 4 moteurs (2 côtés), encodeurs `encoders.h` |
| Breadboard 400 pts | 🔩 | prototypage |

## À calibrer / tester sur le rover réel
- Activer l'IMU (`USE_IMU=1`) et vérifier l'adresse I2C, l'orientation du capteur
  et le **signe** de `HEADING_KP` (aide au cap).
- Gains PID et `REG_TARGET_MAX_PPS` (voir `hardware/README.md` §8).
- Seuils batterie (`BAT_DIVIDER`, `BAT_LOW_V`, `BAT_FULL_V`) et `ENC_PULSES_PER_REV`.
- Seuils de blocage (`BLOCKED_PPS`, `BLOCKED_MS`) selon le terrain.

> Note matériel : le 6 axes n'a **pas de magnétomètre** → le cap affiché est
> **relatif** (intégration du gyro), pas un cap boussole absolu. Pour un sens de
> rotation réel par roue, il faudrait des encodeurs en **quadrature** (2 voies).
