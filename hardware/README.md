# hardware — câblage du rover-4wd

Schéma visuel : **[`cablage.svg`](cablage.svg)** (s'affiche directement sur GitHub).

![Schéma de câblage](cablage.svg)

> ⚠️ Les numéros de broches viennent de [`../firmware/src/config.h`](../firmware/src/config.h).
> **À vérifier sur ta carte réelle** avant de câbler : ne pas entrer en conflit
> avec la caméra (GPIO 4–18) ni la PSRAM octale (GPIO 35–37).
> **Toutes les masses (GND) doivent être reliées entre elles.**

## 1. Alimentation
- **Batterie** : 2× 18650 en série (~7,4 V) → entrée **+12V** du L298N, avec un
  **interrupteur général** sur le +.
- **Moteurs** : alimentés par le L298N (donc par la batterie), **séparés** de la
  logique (le L298N est bruité).
- **ESP32-S3** : via l'USB pendant le développement, **ou** depuis le **+5V**
  régulé du L298N en autonomie (laisser le cavalier 5V-EN si batterie ≤ 12 V).
- **Masse commune** obligatoire : GND batterie = GND L298N = GND ESP32 = GND capteurs.

## 2. Moteurs — L298N (4WD câblé en 2 côtés)
Les 2 moteurs gauches en parallèle sur OUT1/OUT2 (canal A), les 2 droits sur
OUT3/OUT4 (canal B).

| L298N | ESP32-S3 | Rôle |
|---|---|---|
| ENA | GPIO42 | PWM vitesse côté **gauche** |
| IN1 | GPIO41 | sens gauche |
| IN2 | GPIO40 | sens gauche |
| ENB | GPIO39 | PWM vitesse côté **droit** |
| IN3 | GPIO38 | sens droit |
| IN4 | GPIO2  | sens droit |

> Si un côté tourne à l'envers : inverser ses deux fils moteur (ou IN1↔IN2).

## 3. Capteur à ultrasons US-016
| US-016 | ESP32-S3 | Remarque |
|---|---|---|
| VCC | **5V** | |
| GND | GND | |
| TRIG | GPIO1 | sortie ESP (3,3 V) OK |
| ECHO | GPIO14 | **⚠ via pont diviseur** si ECHO sort en 5 V |

Pont diviseur ECHO (5 V → 3,3 V) : ex. **R=1 kΩ** en série + **R=2 kΩ** vers GND
(ou 1 kΩ/1,8 kΩ).

## 4. IMU Grove 6 axes (LSM6DS3, I2C)
| IMU | ESP32-S3 |
|---|---|
| VCC | **3V3** |
| GND | GND |
| SDA | GPIO21 |
| SCL | GPIO47 |

Adresse I2C `0x6A` (ou `0x6B`). Activer dans le firmware avec `USE_IMU=1`.

L'IMU sert à trois fonctions (cahier des charges) :
- **inclinaison dangereuse** (risque de retournement) → arrêt des moteurs ;
- **orientation** : cap relatif intégré depuis le gyro (lacet), affiché dans
  l'interface (pas de magnétomètre → cap relatif, non absolu) ;
- **aide au contrôle de direction** : en ligne droite, le lacet corrige la
  dérive en biaisant le PWM entre les deux côtés (`HEADING_KP` à signer au test).

La **détection de blocage** se fait via les encodeurs (roues immobiles alors que
le rover est commandé à rouler) : arrêt + buzzer en manuel, dégagement en auto.

## 5. Mesure de la batterie (pont diviseur → ADC)
```
VBAT ──[ R1 ]──┬──[ R2 ]── GND
               └──────────→ ESP32 GPIO3 (ADC)
```
L'ADC de l'ESP32 accepte **≤ 3,3 V**. Avec VBAT ≈ 8,4 V (pleine charge), il faut
un rapport ≥ 2,55. Un simple R1=R2 (rapport 2,0) donnerait **4,2 V** → trop.

**Choix conseillé : R1 = 20 kΩ, R2 = 10 kΩ** → rapport 3,0, soit 8,4 V → 2,8 V (OK).
Puis dans `config.h` : `#define BAT_DIVIDER 3.0f`.

| Divise | ESP32-S3 |
|---|---|
| nœud R1/R2 | GPIO3 (ADC) |

## 6. Signalisation
| Élément | ESP32-S3 | Câblage |
|---|---|---|
| LED mode auto | GPIO45 | → résistance 220 Ω → GND |
| LED obstacle | GPIO46 | → résistance 220 Ω → GND |
| Buzzer | GPIO48 | (+)=GPIO, (–)=GND |

> ⚠️ GPIO45/46 sont des broches de **strapping** : au pire, déplacer les LED vers
> d'autres GPIO libres et mettre à jour `config.h`.

## 7. Encodeurs des moteurs TT
Chaque disque codeur passe devant un **module opto-coupleur** (ou capteur Hall)
qui sort une impulsion par fente. On lit **une voie par côté** (vitesse ; le sens
est connu via la commande moteur).

| Module encodeur | ESP32-S3 | Remarque |
|---|---|---|
| VCC | **3V3** | (5 V possible si la voie reste ≤ 3,3 V) |
| GND | GND | |
| voie gauche (OUT) | GPIO44 | ex-U0RXD |
| voie droite (OUT) | GPIO43 | ex-U0TXD |

> ⚠️ GPIO43/44 = **UART0**. Ils ne sont libres que parce que le log passe par
> l'**USB-CDC** (`-DARDUINO_USB_CDC_ON_BOOT=1` dans `platformio.ini`). Si tu
> repasses le log sur l'UART série, déplace les encodeurs sur d'autres GPIO.
>
> `ENC_PULSES_PER_REV` (dans `config.h`) = nombre de fentes du disque : à
> ajuster pour que les tr/min affichés soient justes.

Les tr/min gauche/droite remontent dans la **télémétrie** (`rpmL`/`rpmR`) et
s'affichent dans l'interface (tuile « Vitesse »).

## 8. Régulation de vitesse (PID) — implémentée
Classe `SpeedControl` (`firmware/src/speed_control.h`) : une boucle **PI +
anticipation** par côté asservit le PWM pour atteindre une consigne de vitesse
(impulsions/s déduite du curseur). Les deux côtés visant la même consigne, le
rover **roule droit** et tient sa vitesse (côtes, sol irrégulier).

- Activation : bouton **PWM direct / Régulé (PID)** dans l'interface
  (ou message WebSocket `{"cmd":"reg","on":true}`) ; défaut = `REG_ENABLED_DEFAULT`.
- Boucle cadencée à `REG_PERIOD_MS` (50 ms) dans `loop()`.
- **Gains à calibrer** dans `config.h` (`REG_KP`, `REG_KI`, `REG_KD`, `REG_FF`,
  `REG_TARGET_MAX_PPS`). Méthode : mesurer d'abord `REG_TARGET_MAX_PPS` (pps à
  vitesse max), régler `REG_FF` pour une vitesse à vide correcte, puis monter
  `REG_KP`, puis `REG_KI` ; `REG_KD` seulement si oscillations.

> Encodeur mono-voie = **vitesse** (sens connu via la commande). Pour de
> l'odométrie/sens réel, il faudrait des encodeurs en quadrature (2 voies).

## À venir
- Schéma de câblage détaillé par un outil EDA (Fritzing/KiCad) si besoin.
- Calibration terrain des gains PID et de `REG_TARGET_MAX_PPS`.
