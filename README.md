# Sondes de privilèges GoldHEN sur PS4 11.00

Ce dépôt compare deux builds identiques côté runtime PS4-Kit. Le PRX GoldHEN est chargé uniquement pour certains Title IDs dans `plugins.ini`, afin de garder un vrai témoin sans privilèges.

## Deux PKG

| PKG sur la PS4 | Title ID | Configuration du PRX | Rapport |
|---|---|---|---|
| `GHPR00001-privileges-off-01.04.pkg` | `GHPR00001` | Aucune entrée : sonde sans PRX | `/data/gh_probe_privileges_off_v104.txt`, sinon `/savedata0/gh_probe_privileges_off_v104.txt` |
| `GHPR00002-privileges-on-01.04.pkg` | `GHPR00002` | PRX chargé par section Title ID | `/data/gh_probe_privileges_on_v104.txt`, sinon `/savedata0/gh_probe_privileges_on_v104.txt` |

Les deux sondes utilisent le même export runtime PS4-Kit, sans initialisation GoldHEN intégrée au binaire. Cela isole le chargement du PRX. Les rapports complets sont aussi écrits sur stdout pour pouvoir les récupérer dans klog même quand la sonde ne peut pas écrire dans `/data`.

## Configuration actuelle de `plugins.ini`

Le fichier actif n’a pas de section `[default]`. Le PRX est chargé pour `GHPR00002`, `KODI02200` et `VLCP03024`. `GHPR00001` est volontairement absent pour rester sans privilèges. L’entrée existante de `yt_adblock.prx` sous `CUSA01015` est conservée.

Cette configuration donne les privilèges à Kodi et VLC au démarrage via GoldHEN. Aucun appel syscall 500 supplémentaire dans leurs sources n’est nécessaire avec ce mode. Les autres applications ne chargent plus ce PRX tant que leur Title ID n’est pas ajouté. Le modèle exact est dans [plugins.ini.probe-test](config/plugins.ini.probe-test).

## Mesures de la sonde

La sonde consigne UID/GID, `stat/lstat`, `fstat` sur des descripteurs ouverts, l’accès à une base système en lecture d’un octet, l’ouverture/lecture d’un bloc de 2048 octets du lecteur optique sans journaliser son contenu, les nœuds `/dev/bt`, `/dev/wlanbt`, `ugen*` et `uhid*`, et la résolution de quelques symboles Bluetooth sans les appeler. Elle teste aussi TCP/80, mDNS/SSDP avec et sans `SO_REUSEPORT`, et attend 250 ms de réception si le socket mDNS peut être lié. Aucun paquet n’est envoyé.

Pour la température, elle essaie les symboles libkernel puis les IOCTL documentés de `/dev/sbi` : CPU `0x4004A501` et SoC `0xC008A502` (IDs 0 à 15, borne de sécurité). Elle n’envoie aucune commande de ventilateur/ICC, n’écrit aucun fichier système, ne lit aucun contenu de disque dans les logs, et n’exécute pas de code généré.

## État

- 🟢 Les sondes 01.04 sont compilées avec l’export runtime PS4-Kit actuel et passent `pkg_validate`.
- 🟢 Les PKG 01.04 ont été transférés dans `/data/pkg`, puis relus et vérifiés par SHA-256.
- 🟢 `plugins.ini` cible GHPR00002/Kodi/VLC; GHPR00001 reste le témoin sans PRX.
- 🟢 Les rapports 01.02 confirment UID 1 sans PRX et UID 0 avec PRX, avec accès USB et lecture de température seulement en mode PRX pour les appels testés.
- ⚪ Les tests élargis 01.04 (`lstat/fstat`, lecture optique, nœuds Bluetooth/USB et `SO_REUSEPORT`) attendent leur lancement sur la PS4.
- ⚪ Les sockets raw ICMP et la transition RW→RX réussissent déjà dans les deux modes; ils ne distinguent pas l’élévation dans ce test.
