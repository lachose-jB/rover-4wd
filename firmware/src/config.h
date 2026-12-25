// =============================================================================
//  config.h — rover-4wd — configuration centrale (brochage + réglages)
// =============================================================================
//  ⚠️  À VÉRIFIER / ADAPTER À TA CARTE AVANT DE CÂBLER.
//
//  Contraintes ESP32-S3 (Freenove ESP32-S3-WROOM CAM) :
//   - La caméra OV2640 occupe les GPIO 4,5,6,7,8,9,10,11,12,13,15,16,17,18.
//   - La PSRAM octale (OPI) réserve les GPIO 35,36,37  -> NE PAS utiliser.
//   - GPIO 19,20 = USB (D-/D+) si tu utilises l'USB natif -> éviter.
//   - GPIO 0,3,45,46 = strapping (état au boot sensible) -> prudence.
//
//  Les broches ci-dessous évitent la caméra et la PSRAM, mais DOIVENT être
//  confirmées sur ta carte réelle (sérigraphie + schéma Freenove).
// =============================================================================
#pragma once

// ---------------------------------------------------------------------------
// 1) Réseau WiFi
// ---------------------------------------------------------------------------
#define WIFI_SSID        "Freebox-38EE48"   // <-- ton SSID
#define WIFI_PASSWORD    "A_REMPLIR"        // <-- ton mot de passe WiFi
#define WIFI_HOSTNAME    "rover-4wd"
// Repli en point d'accès si la connexion échoue (utile en terrain) :
#define AP_FALLBACK_SSID "rover-4wd"
#define AP_FALLBACK_PASS "rover1234"        // >= 8 caractères

// ---------------------------------------------------------------------------
// 2) Moteurs — pont en H L298N (4WD câblé en 2 côtés : gauche = A, droite = B)
//    ENA/ENB = PWM de vitesse ; INx = sens de rotation.
// ---------------------------------------------------------------------------
#define PIN_MOT_ENA   42   // PWM côté gauche
#define PIN_MOT_IN1   41
#define PIN_MOT_IN2   40
#define PIN_MOT_ENB   39   // PWM côté droit
#define PIN_MOT_IN3   38
#define PIN_MOT_IN4    2

#define MOTOR_PWM_FREQ   20000  // 20 kHz = hors du spectre audible
#define MOTOR_PWM_BITS   8      // résolution PWM (0..255)
#define MOTOR_SPEED_MIN  60     // en-dessous, les moteurs TT ne tournent pas

// ---------------------------------------------------------------------------
// 3) Capteur à ultrasons US-016 (mode écho type HC-SR04 : TRIG + ECHO)
//    ⚠️ ECHO peut sortir en 5 V : prévoir un pont diviseur vers l'ESP32 (3,3 V).
//    (US-016 a aussi un mode sortie analogique : voir sensors — non utilisé ici.)
// ---------------------------------------------------------------------------
#define PIN_US_TRIG    1
#define PIN_US_ECHO   14
#define OBSTACLE_STOP_CM   20   // seuil d'arrêt anti-collision (mode manuel)
#define OBSTACLE_SLOW_CM   40   // seuil de ralentissement
#define US_TIMEOUT_US   25000   // ~4 m max

// ---------------------------------------------------------------------------
// 4) IMU Grove 6 axes (LSM6DS3) sur I2C
// ---------------------------------------------------------------------------
#define PIN_I2C_SDA   21
#define PIN_I2C_SCL   47
#define IMU_I2C_ADDR  0x6A      // 0x6A ou 0x6B selon le module
#define TILT_WARN_DEG   35      // inclinaison = risque de retournement
// Aide au contrôle de direction : en ligne droite, le gyro (lacet) corrige la
// dérive en biaisant le PWM entre les deux côtés. Actif seulement si USE_IMU=1.
#define HEADING_ASSIST    1     // 0 = désactivé
#define HEADING_KP      0.8f    // PWM de correction par °/s (régler/signer au test)
#define HEADING_MAX_CORR  60    // bornage de la correction (PWM)

// ---------------------------------------------------------------------------
// 5) Surveillance batterie (pont diviseur -> ADC)
//    Vbat = Vadc * (R1+R2)/R2.  Adapter DIVIDER à tes résistances.
// ---------------------------------------------------------------------------
#define PIN_BAT_ADC    3
// Rapport = (R1+R2)/R2. À 8,4 V pleine charge, l'ADC (max 3,3 V) impose
// un rapport >= 2,55. Conseillé : R1=20k, R2=10k -> 3.0 (8,4 V -> 2,8 V).
#define BAT_DIVIDER    3.0f     // R1=20k, R2=10k
#define BAT_LOW_V      6.6f     // seuil alerte (2x 18650 ~ 6,4 V déchargé)
#define BAT_FULL_V     8.4f     // 2x 18650 pleins

// ---------------------------------------------------------------------------
// 6) Signalisation
// ---------------------------------------------------------------------------
#define PIN_LED_MODE      45    // allumée = mode automatique (⚠ strapping)
#define PIN_LED_OBSTACLE  46    // allumée = obstacle proche (⚠ strapping)
#define PIN_BUZZER        48    // bip obstacle / batterie faible (0 = désactivé)

// ---------------------------------------------------------------------------
// 7) Encodeurs (disques codeurs des moteurs TT) — 1 voie par côté
//    Sortie du module opto/Hall = impulsions. On compte par interruption.
//    ⚠ GPIO43/44 = UART0 : libres UNIQUEMENT si le log passe par l'USB-CDC
//      (flag ARDUINO_USB_CDC_ON_BOOT=1, déjà dans platformio.ini).
//    1 voie = vitesse (pas le sens) ; le sens est connu via la commande moteur.
// ---------------------------------------------------------------------------
#define PIN_ENC_LEFT     44
#define PIN_ENC_RIGHT    43
#define ENC_PULSES_PER_REV  20   // fentes du disque codeur (à ajuster)

// ---------------------------------------------------------------------------
// 8) Sécurité / failsafe
// ---------------------------------------------------------------------------
#define FAILSAFE_MS        500  // sans commande reçue -> arrêt moteurs
#define TELEMETRY_MS       200  // période d'envoi de la télémétrie (ms)
#define CAM_STREAM_PORT     81  // port HTTP du flux vidéo MJPEG

// ---------------------------------------------------------------------------
// 9) Régulation de vitesse (PID) sur les encodeurs
//    Chaque côté asservit son PWM pour atteindre une consigne de vitesse
//    (impulsions/s), déduite du curseur de vitesse. But : rouler droit et
//    tenir la vitesse malgré les écarts moteurs / le terrain.
//    ⚠ Gains à CALIBRER sur le rover réel (voir hardware/README.md).
// ---------------------------------------------------------------------------
#define REG_ENABLED_DEFAULT  0     // 1 = PID actif au démarrage
#define REG_PERIOD_MS        50    // période de la boucle de régulation
#define REG_TARGET_MAX_PPS   400.0f // impulsions/s à vitesse max (à mesurer)
#define REG_KP               0.25f  // gain proportionnel
#define REG_KI               0.60f  // gain intégral (1/s)
#define REG_KD               0.00f  // gain dérivé (0 par défaut : encodeur bruité)
#define REG_FF               0.70f  // anticipation (0..1) : PWM de base ~ consigne
#define REG_I_CLAMP          200.0f // bornage de l'intégrale (anti-windup)

// ---------------------------------------------------------------------------
// 10) Détection de blocage (via les encodeurs)
//     Commandé à rouler mais roues quasi immobiles -> rover bloqué.
// ---------------------------------------------------------------------------
#define BLOCKED_PPS    6.0f    // en dessous = roues considérées immobiles
#define BLOCKED_MS     700     // durée d'immobilité (commandé) avant alerte
#define BLOCKED_HOLD_MS 1500   // temps d'arrêt après détection (manuel)
