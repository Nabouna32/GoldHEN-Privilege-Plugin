# Sondes de privilèges GoldHEN sur PS4 11.00

Ce dépôt compare deux builds identiques côté runtime PS4-Kit. Le PRX GoldHEN est chargé uniquement pour certains Title IDs dans `plugins.ini`, afin de garder un vrai témoin sans privilèges.

## Deux PKG

| PKG sur la PS4 | Title ID | Configuration du PRX | Rapport |
|---|---|---|---|
| `GHPR00001-privileges-off-01.02.pkg` | `GHPR00001` | Aucune entrée : sonde sans PRX | `/data/gh_probe_privileges_off.txt`, sinon `/savedata0/gh_probe_privileges_off.txt` |
| `GHPR00002-privileges-on-01.02.pkg` | `GHPR00002` | PRX chargé par section Title ID | `/data/gh_probe_privileges_on.txt`, sinon `/savedata0/gh_probe_privileges_on.txt` |

Les deux sondes utilisent le même export runtime PS4-Kit, sans initialisation GoldHEN intégrée au binaire. Cela isole le chargement du PRX. Les rapports complets sont aussi écrits sur stdout pour pouvoir les récupérer dans klog même quand la sonde ne peut pas écrire dans `/data`.

## Configuration actuelle de `plugins.ini`

Le fichier actif n’a pas de section `[default]`. Le PRX est chargé pour `GHPR00002`, `KODI02200` et `VLCP03024`. `GHPR00001` est volontairement absent pour rester sans privilèges. L’entrée existante de `yt_adblock.prx` sous `CUSA01015` est conservée.

Cette configuration donne les privilèges à Kodi et VLC au démarrage via GoldHEN. Aucun appel syscall 500 supplémentaire dans leurs sources n’est nécessaire avec ce mode. Les autres applications ne chargent plus ce PRX tant que leur Title ID n’est pas ajouté. Le modèle exact est dans [plugins.ini.probe-test](config/plugins.ini.probe-test).

## Mesures de la sonde

La sonde consigne l’identité UID/GID, les chemins système et USB, la lecture d’un petit fichier témoin USB, l’ouverture en lecture seule de quelques périphériques, les sysctl, les interfaces réseau, un bind TCP sur le port 80, les adhésions multicast mDNS/SSDP et la création d’un socket raw ICMP sans envoyer de paquet.

Pour la température, elle essaie les symboles libkernel puis les IOCTL documentés de `/dev/sbi` : CPU `0x4004A501` et SoC `0xC008A502` (IDs 0 à 15, borne de sécurité). Les appels de ventilateur/ICC, les lectures de disque et les écritures système ne sont pas exécutés. Une transition mémoire RW vers RX est mesurée, mais aucun code généré n’est exécuté.

## État

- 🟢 Sources recompilées avec le runtime PS4-Kit actuel; les deux PKG 01.02 passent `pkg_validate`.
- 🟢 Les deux PKG ont été transférés dans `/data/pkg`; tailles et SHA-256 relus après transfert.
- 🟢 `plugins.ini` ciblé installé et relu octet par octet; sauvegarde sur la PS4 : `/data/GoldHEN/plugins.ini.backup-privilege-probes-20261231-01`.
- 🟢 Résultats 01.02 récupérés : GHPR00001 reste UID 1 et échoue sur USB, `/dev/sbi` et bind TCP/80; GHPR00002 passe UID 0, lit le témoin USB et le capteur `/dev/sbi` (CPU 63 °C; SoC 55–63 °C).
- 🟠 mDNS bind `EADDRINUSE` côté PRX (port occupé); `getifaddrs()` renvoie `ENOTSUP` dans les deux modes. Les sockets raw ICMP et la transition RW→RX réussissent déjà sans PRX; ils ne distinguent pas les modes ici.
- ⚪ La visibilité d’un nœud ou un UID 0 ne prouve pas à lui seul que toutes les opérations associées sont permises. Les rapports complets sont dans [docs/evidence](docs/evidence/2027-01-01-privileges-off.log) et [le rapport avec PRX](docs/evidence/2027-01-01-privileges-on.log).
