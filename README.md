# rover-4wd

Petit **rover 4 roues motrices** piloté depuis une interface web (téléphone ou ordinateur),
avec **flux vidéo en direct**, **évitement d'obstacles** par capteur à ultrasons et deux modes
de fonctionnement (manuel / automatique).

## Fonctionnalités

- **Mode manuel** : direction (avant, arrière, gauche, droite, rotation 360°) via une croix
  directionnelle + réglage de la vitesse. Protection anti-collision : arrêt si un obstacle est trop proche.
- **Mode automatique** : le rover avance seul, détecte les obstacles, s'arrête, recule, tourne, repart.
- **Vidéo en direct** depuis la caméra, affichée dans l'interface.
- **Interface web** : vidéo, boutons de direction, curseur de vitesse, bascule Auto/Manuel,
  arrêt d'urgence, affichage distance / batterie / orientation.
- **Signalisation LEDs** : mode actif, alerte obstacle.

## Sécurité (fortement recommandé)

- **Arrêt d'urgence** : bouton dans l'interface + interrupteur physique sur la batterie.
- **Failsafe** : liaison perdue (WiFi/UART) → moteurs coupés sous ~500 ms.
- **Surveillance batterie** : alerte batterie faible (diviseur de tension vers l'ADC).
- **Buzzer** (option) : alerte obstacle / batterie faible.
- **IMU** : détection de blocage, d'inclinaison dangereuse (risque de retournement), aide au contrôle de direction.

## Arborescence

```
rover-4wd/
├── docs/        Cahier des charges, matériel (BOM), architecture, journal de dev
├── firmware/    Code embarqué ESP32-S3 (PlatformIO/Arduino) + UI dans data/
├── web/         (réservé à une interface externe future)
└── hardware/    Câblage, brochage, schémas — à venir
```

## État

Squelette fonctionnel en place (carte **ESP32-S3 + caméra**, **PlatformIO/Arduino**) :
firmware (caméra MJPEG, moteurs L298N, US-016, batterie, IMU en option, failsafe,
machine à états manuel/auto, WebSocket) et interface web embarquée.

- Pour compiler/flasher : [`firmware/README.md`](firmware/README.md)
- Suivi des étapes : [`docs/journal-dev.md`](docs/journal-dev.md)
- Cahier des charges : [`docs/cahier-des-charges.md`](docs/cahier-des-charges.md) · Matériel : [`docs/materiel.md`](docs/materiel.md)

⚠️ Avant câblage : vérifier le brochage dans `firmware/src/config.h` et renseigner le WiFi.
