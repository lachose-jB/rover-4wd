# Journal de développement — rover-4wd

> Chaque étape du projet est consignée ici, dans l'ordre, avec les choix faits
> et ce qui reste à vérifier.

## Étape 0 — Cadrage (25/12/2026)
- Reprise du brief (`docs/cahier-des-charges.md`) : rover 4WD, pilotage web,
  vidéo en direct, évitement d'obstacles, modes manuel/auto, sécurité (arrêt
  d'urgence, failsafe, batterie, IMU).
- Matériel listé dans `docs/materiel.md` (châssis 4WD, L298N, US-016, IMU Grove
  6 axes, 2× 18650).
- **Décisions** : carte = **ESP32-S3 + caméra** (Freenove ESP32-S3-WROOM CAM,
  caméra intégrée + beaucoup de GPIO) ; environnement = **PlatformIO + Arduino**.

## Étape 1 — Squelette du projet PlatformIO
- `firmware/platformio.ini` : environnement `esp32s3-rover`, PSRAM octale (OPI),
  système de fichiers LittleFS, libs `ESPAsyncWebServer` + `ArduinoJson`
  (IMU en option, voir plus bas).
- Arborescence `firmware/src/` (modules) et `firmware/data/` (interface web).

## Étape 2 — Brochage centralisé
- `src/config.h` : **toutes** les broches et constantes au même endroit, avec
  avertissements de conflit (caméra = GPIO 4–18, PSRAM octale = 35–37, USB =
  19/20, strapping = 0/3/45/46).
- `src/camera_pins.h` : brochage caméra OV2640 de la Freenove ESP32-S3.
- ⚠️ **À faire par toi** : confirmer chaque broche périphérique sur ta carte
  réelle avant de câbler, et renseigner `WIFI_SSID` / `WIFI_PASSWORD`.

## Étape 3 — Modules matériels
- `src/motors.h` : classe `Motors` — L298N câblé en 2 côtés (gauche=canal A,
  droite=canal B), vitesse en PWM LEDC (20 kHz), directions F/B/L/R + rotation
  sur place, `stop()`. Seuil `MOTOR_SPEED_MIN` pour vaincre l'inertie des TT.
- `src/sensors.h` : US-016 en mode écho (médiane de 3 mesures pour filtrer les
  parasites) + mesure batterie via pont diviseur (`analogReadMilliVolts`,
  calibré d'usine sur ESP32-S3).
- `src/imu.h` : IMU LSM6DS3 (inclinaison pitch/roll + alerte retournement).
  **Sous `#define USE_IMU`** : à 0 par défaut (stub) pour que le projet compile
  sans la lib ; passer à 1 après avoir installé la lib Seeed LSM6DS3.

## Étape 4 — Firmware principal (`src/main.cpp`)
- **Caméra** : flux MJPEG servi par `esp_http_server` sur le port 81
  (`/stream`), schéma éprouvé de l'exemple CameraWebServer.
- **Réseau** : connexion STA, repli automatique en point d'accès (`rover-4wd`)
  si le WiFi n'est pas joignable (utile en terrain).
- **Serveur web + WebSocket** (port 80) : UI servie depuis LittleFS, commandes
  et télémétrie via `/ws` (protocole JSON documenté en tête de `main.cpp`).
- **Machine à états** : MANUEL (anti-collision : blocage de la marche avant si
  obstacle < `OBSTACLE_STOP_CM`, ralentissement avant) / AUTO (avance, recule,
  tourne devant un obstacle).
- **Sécurité** : arrêt d'urgence verrouillant, **failsafe** (aucune commande
  depuis `FAILSAFE_MS` → arrêt), coupure si inclinaison dangereuse (IMU),
  buzzer sur obstacle ou batterie < 10 %.
- **Signalisation** : LED mode auto, LED obstacle.

## Étape 5 — Interface web (`data/index.html`)
- Page autonome (HTML/CSS/JS) : vidéo (`<img>` vers le flux :81), croix
  directionnelle (maintien appuyé = roule, relâché = stop ; flèches clavier
  pour tester au PC), curseur de vitesse, bascule Manuel/Auto, bouton
  d'arrêt d'urgence, bandeau de télémétrie (distance, batterie, inclinaison,
  vitesse). Reconnexion WebSocket automatique.

## Étape 6 — Schéma de câblage (`hardware/`)
- `hardware/cablage.svg` : schéma visuel (ESP32-S3 au centre, L298N, US-016,
  IMU, pont diviseur batterie, LED/buzzer, batterie), fils colorés par type
  (+V / GND / signal / PWM / I2C / ADC) + légende. S'affiche sur GitHub.
- `hardware/README.md` : tables de câblage précises (par module), notes
  d'alimentation (masse commune, alim moteurs séparée), pont diviseur ECHO
  US-016 (5 V→3,3 V), et **calcul du pont diviseur batterie**.
- **Correction** : `BAT_DIVIDER` passé de 2.0 à **3.0** (R1=20k/R2=10k) — avec
  2.0 (R1=R2), l'ADC aurait vu 4,2 V à pleine charge, au-dessus des 3,3 V max.

## Étape 7 — Encodeurs des moteurs TT
- `src/encoders.h` : comptage des impulsions par **interruption** (1 voie par
  côté), estimation de la vitesse (impulsions/s et tr/min) dans `update()`.
- Broches : **GPIO44 (gauche) / GPIO43 (droite)** = UART0, libérées en passant
  le log sur **USB-CDC** (`-DARDUINO_USB_CDC_ON_BOOT=1` ajouté à `platformio.ini`),
  car tous les autres GPIO étaient déjà pris par la caméra/PSRAM.
- Intégration `main.cpp` : `encoders.begin()`, `encoders.update()` périodique,
  champs **`rpmL`/`rpmR`** dans la télémétrie.
- Interface : tuile « Vitesse » = tr/min gauche/droite mesurés.
- Schéma : voie encodeur ajoutée (orange) dans `hardware/cablage.svg`, section
  dédiée dans `hardware/README.md` (câblage + `ENC_PULSES_PER_REV`).
- Régulation PID (boucle fermée) laissée en prochaine étape documentée.

## Étape 8 — Dossier technique PDF
- `docs/dossier-technique-rover-4wd.pdf` : document de synthèse du projet
  (présentation, fonctionnalités, matériel, architecture, brochage, protocole,
  sécurité, build/flash), généré depuis `docs/dossier-technique.html`.

## Étape 9 — Régulation de vitesse PID (boucle fermée)
- `src/speed_control.h` : classe `SpeedControl`, une boucle **PI + anticipation**
  par côté (anti-windup sur l'intégrale), consigne en impulsions/s déduite du
  curseur ; les deux côtés visant la même consigne → le rover roule droit.
- `config.h` : section 9 (gains `REG_KP/KI/KD/FF`, `REG_TARGET_MAX_PPS`,
  `REG_PERIOD_MS`, `REG_ENABLED_DEFAULT`, anti-windup `REG_I_CLAMP`).
- `motors.h` : ajout de `driveSides(dir, pwmL, pwmR)` (PWM distinct par côté).
- `main.cpp` : boucle de contrôle cadencée à `REG_PERIOD_MS` (calcule `dt`, met
  à jour les encodeurs, décide des moteurs) ; `applyManual(dt)` utilise le PID si
  activé, sinon PWM direct ; commande WebSocket `{"cmd":"reg","on":…}` ; champ
  télémétrie `reg`.
- Interface : bascule **PWM direct / Régulé (PID)**, synchronisée sur l'état réel.
- Mode auto laissé en boucle ouverte pour l'instant (simple).
- **Gains à calibrer** sur le rover réel (méthode dans `hardware/README.md` §8).

## Étape 10 — Conformité cahier des charges : options IMU
Relecture du cahier des charges (`/home/az3t0/Documents/robo`) ; trois points
liés à l'IMU manquaient, ajoutés ici :
- **Affichage de l'orientation** : `imu.h` lit le gyroscope (`gyroZ`), `main.cpp`
  intègre un **cap relatif** (`heading`, °) remonté en télémétrie et affiché
  dans l'interface (tuile « Orientation »).
- **Détection de blocage** : via les encodeurs — commandé à rouler mais roues
  immobiles (`BLOCKED_PPS`/`BLOCKED_MS`) → drapeau `blocked`, arrêt + buzzer en
  manuel, manœuvre de dégagement (recule + tourne) en auto.
- **Aide au contrôle de direction** : en ligne droite, le lacet (`gyroZ`) biaise
  le PWM entre les deux côtés pour contrer la dérive (`HEADING_KP`,
  `HEADING_MAX_CORR`), actif si `USE_IMU=1`.
- Doc de suivi : `docs/conformite-cahier-des-charges.md` (tableau exigence →
  statut → emplacement).

## Reste à faire (prochaines étapes)
- [ ] Confirmer/ajuster le brochage périphérique sur la carte réelle.
- [ ] Niveaux logiques US-016 ECHO (pont diviseur si 5 V) et alimentation
      moteurs séparée de la logique.
- [ ] Activer et tester l'IMU (`USE_IMU=1`).
- [ ] Calibrer `BAT_DIVIDER`, `BAT_LOW_V`, `BAT_FULL_V`, `ENC_PULSES_PER_REV`.
- [ ] Mesurer `REG_TARGET_MAX_PPS` et régler les gains PID en roulant.
- [ ] Premier essai : `pio run -t upload` puis `pio run -t uploadfs`.
