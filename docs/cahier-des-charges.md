# Cahier des charges

## 1. Présentation

L'objectif est de réaliser un petit rover (robot à roues) capable de se déplacer dans toutes
les directions, de transmettre la vidéo de sa caméra en direct et d'éviter les obstacles grâce
à un capteur à ultrasons. Il se pilote depuis une interface web (téléphone ou ordinateur) et
propose deux modes de fonctionnement.

## 1.1 Fonctionnalités

- **Mode manuel** : l'utilisateur dirige le rover (avant, arrière, gauche, droite, rotation 360°)
  avec une croix directionnelle et règle la vitesse. Une protection anti-collision arrête le rover
  si un obstacle est trop proche.
- **Mode automatique** : le rover avance seul, détecte les obstacles, s'arrête, recule, tourne, repart.
- **Flux vidéo en direct** depuis la caméra, affiché dans l'interface.
- **Interface web** : vidéo, boutons de direction, curseur de vitesse, bouton Auto/Manuel,
  bouton d'arrêt d'urgence, affichage de la distance, de la batterie et de l'orientation.
- **Signalisation par LEDs** : mode actif, alerte obstacle.

## 1.2 Options ajoutées (fortement recommandées)

- **Arrêt d'urgence** : bouton dans l'interface et interrupteur physique sur la batterie.
- **Failsafe** : si la liaison est perdue (WiFi ou UART), les moteurs s'arrêtent après ~500 ms.
- **Surveillance de la batterie** avec alerte de batterie faible (diviseur de tension vers l'ADC).
- **Buzzer** (optionnel) pour l'alerte obstacle ou batterie faible.
- **IMU** : détection de blocage, d'inclinaison dangereuse (risque de retournement), aide au contrôle de direction.
