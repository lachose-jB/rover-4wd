# web

L'interface de pilotage est **embarquée dans le firmware** et servie depuis la
mémoire flash de l'ESP32 (LittleFS). Son code se trouve donc dans :

➡️ [`../firmware/data/index.html`](../firmware/data/index.html)

Elle est téléversée sur la carte avec `pio run -t uploadfs` (voir
[`../firmware/README.md`](../firmware/README.md)).

Ce dossier `web/` est réservé à une éventuelle **interface externe** future
(ex. appli web hébergée hors de la carte, tableau de bord). Vide pour l'instant.
