# Matériel (BOM)

| Composant | Rôle |
|---|---|
| Châssis robot 4WD (plaque métal bleu, 4 roues, 4 moteurs TT jaunes + disques codeurs) | Base mobile |
| Module pilote moteur double pont en H **L298N** | Commande des 4 moteurs CC |
| Capteur de distance à ultrasons **US-016** | Mesure de distance / évitement d'obstacles |
| Module **6 axes Grove** (accéléromètre + gyroscope, Seeed Studio) + câble Grove | IMU : inclinaison, blocage, aide direction |
| Plaque d'essai (breadboard) demi-taille, 400 points | Prototypage câblage |
| 2 porte-piles (format type 18650) | Alimentation |

## À préciser / à venir

- **Carte principale** : ESP32 / ESP32-CAM (flux vidéo + WiFi) — à confirmer.
- **Caméra** : module caméra (OV2640 si ESP32-CAM).
- Diviseur de tension pour la mesure de batterie (vers l'ADC).
- LEDs de signalisation + résistances.
- Buzzer (option).
