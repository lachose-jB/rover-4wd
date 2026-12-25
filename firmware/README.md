# firmware — rover-4wd (ESP32-S3 + caméra)

Firmware Arduino/PlatformIO : caméra MJPEG, pilotage moteurs L298N, capteur
US-016, batterie, IMU (option), interface web + WebSocket, sécurité/failsafe.

## Prérequis
- [PlatformIO](https://platformio.org/) (CLI ou extension VS Code).
- Carte **ESP32-S3 avec PSRAM octale** + caméra OV2640 (réf. Freenove
  ESP32-S3-WROOM CAM). Adapter `board` / `camera_pins.h` pour une autre carte.

## Configuration (avant tout)
Éditer `src/config.h` :
1. `WIFI_SSID` / `WIFI_PASSWORD`.
2. **Vérifier toutes les broches périphériques** (moteurs, US-016, I2C, ADC,
   LED, buzzer) : elles ne doivent entrer en conflit ni avec la caméra
   (GPIO 4–18) ni avec la PSRAM octale (GPIO 35–37).

## Câblage (résumé)
| Bloc | Broches (défaut, à confirmer) |
|---|---|
| L298N gauche | ENA=42, IN1=41, IN2=40 |
| L298N droite | ENB=39, IN3=38, IN4=2 |
| US-016 | TRIG=1, ECHO=14 (⚠ pont diviseur si ECHO=5 V) |
| IMU (I2C) | SDA=21, SCL=47 |
| Batterie | ADC=3 (via pont diviseur) |
| LED mode / obstacle | 45 / 46 |
| Buzzer | 48 |

> Alimenter les moteurs sur une source séparée de la logique (le L298N est
> bruité) ; relier les masses (GND commun).

## Compiler / téléverser
```bash
cd firmware
pio run                 # compiler
pio run -t upload       # flasher le firmware
pio run -t uploadfs     # téléverser l'interface web (data/ -> LittleFS)
pio device monitor      # voir l'IP et les logs (115200 bauds)
```

## Utilisation
1. À la mise sous tension, le rover se connecte au WiFi (sinon il crée le point
   d'accès `rover-4wd` / `rover1234`).
2. Récupérer l'IP dans le moniteur série, ouvrir `http://<ip>/` depuis un
   téléphone ou un PC du même réseau.
3. La vidéo vient de `http://<ip>:81/stream`, les commandes passent par le
   WebSocket `/ws`.

## Protocole WebSocket
Voir l'en-tête de [`src/main.cpp`](src/main.cpp) (messages JSON `drive` / `mode`
/ `estop` / `clear`, et format de la télémétrie).

## Activer l'IMU
1. Décommenter la lib dans `platformio.ini` (`Seeed Arduino LSM6DS3`).
2. Passer `-DUSE_IMU=1` dans `build_flags`.
3. Recompiler : l'inclinaison coupe les moteurs au-delà de `TILT_WARN_DEG`.

Historique détaillé des étapes : [`../docs/journal-dev.md`](../docs/journal-dev.md).
