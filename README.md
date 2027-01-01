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

Les tests 01.04 ont mesuré `stat/lstat/fstat`, l’accès USB et à `app.db`, un bloc brut de `/dev/cd0`, les nœuds Bluetooth/USB et le partage mDNS de 5353. Les résultats détaillés sont dans la [matrice de preuves](docs/privilege-access-evidence.md). Le prochain passage se concentrera sur les requêtes mDNS/SSDP réelles, les API NetCtl, et l’identification ISO/UDF du média optique.

Pour la température, elle essaie les symboles libkernel puis les IOCTL documentés de `/dev/sbi` : CPU `0x4004A501` et SoC `0xC008A502` (IDs 0 à 15, borne de sécurité). Elle n’envoie aucune commande de ventilateur/ICC, n’écrit aucun fichier système, ne lit aucun contenu de disque dans les logs, et n’exécute pas de code généré.

## État

- 🟢 Les sondes 01.04 sont compilées avec l’export runtime PS4-Kit actuel et passent `pkg_validate`.
- 🟢 Les PKG 01.04 ont été transférés dans `/data/pkg`, puis relus et vérifiés par SHA-256.
- 🟢 `plugins.ini` cible GHPR00002/Kodi/VLC; GHPR00001 reste le témoin sans PRX.
- 🟢 Rapports 01.02 et 01.04 récupérés. `lstat()` renvoie EPERM sans PRX; avec PRX, `/dev/cd0` permet une lecture brute de 2048 octets et `/system_data/priv/mms/app.db` une lecture d’un octet.
- 🟢 `/dev/bt` s’ouvre dans les deux modes; `/dev/wlanbt` et `/dev/ugen0.2` sont visibles uniquement avec PRX. Le chargement dynamique `dlopen` n’est pas pris en charge dans ce runtime.
- 🟢 `SO_REUSEPORT` permet au mode PRX de se lier à UDP/5353; aucune réponse mDNS n’est arrivée pendant 250 ms.
- ⚪ Les requêtes DNS-SD/SSDP réelles, NetCtl et les signatures ISO/UDF attendent la prochaine sonde.
