# Architecture (ébauche)

## Modules

- **firmware/** — code embarqué (carte ESP32) :
  - pilotage moteurs (L298N, PWM vitesse),
  - lecture US-016 (distance) + logique anti-collision,
  - lecture IMU 6 axes,
  - serveur web embarqué + WebSocket pour commandes temps réel,
  - flux caméra (MJPEG),
  - machine à états manuel/auto,
  - **failsafe** (coupure moteurs si perte de liaison).
- **web/** — interface de pilotage (vidéo, croix directionnelle, vitesse, Auto/Manuel, arrêt d'urgence,
  télémétrie distance/batterie/orientation).
- **hardware/** — brochage, câblage, schémas.

## Points de vigilance

- Latence commande ↔ moteurs (WebSocket plutôt que HTTP polling).
- Watchdog / failsafe prioritaire sur toute commande.
- Isolation alimentation moteurs / logique (bruit L298N).
