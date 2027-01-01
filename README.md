# Sondes de privilèges GoldHEN sur PS4 11.00

Ce dépôt compare deux builds identiques côté runtime PS4-Kit. Le PRX GoldHEN est chargé uniquement pour certains Title IDs dans `plugins.ini`, afin de garder un vrai témoin sans privilèges.

## Compilation dans WSL

- `make probes` (ou `make`) construit les deux PKG 01.06 avec PS4-Kit.
- `make plugin` compile le PRX GoldHEN final.
- Les commandes, outils requis et étapes d’installation sont dans [docs/BUILDING.md](docs/BUILDING.md).

## Deux PKG

| PKG sur la PS4 | Title ID | Configuration du PRX | Rapport |
|---|---|---|---|
| `GHPR00001-privileges-off-01.06.pkg` | `GHPR00001` | Aucune entrée : sonde sans PRX | `/data/gh_probe_privileges_off_v106.txt`, sinon `/savedata0/gh_probe_privileges_off_v106.txt` |
| `GHPR00002-privileges-on-01.06.pkg` | `GHPR00002` | PRX chargé par section Title ID | `/data/gh_probe_privileges_on_v106.txt`, sinon `/savedata0/gh_probe_privileges_on_v106.txt` |

Les deux sondes utilisent le même export runtime PS4-Kit, sans initialisation GoldHEN intégrée au binaire. Cela isole le chargement du PRX. Les rapports complets sont aussi écrits sur stdout pour pouvoir les récupérer dans klog même quand la sonde ne peut pas écrire dans `/data`.

## Configuration actuelle de `plugins.ini`

Le fichier actif n’a pas de section `[default]`. Le PRX est chargé pour `GHPR00002`, `KODI02200` et `VLCP03024`. `GHPR00001` est volontairement absent pour rester sans privilèges. L’entrée existante de `yt_adblock.prx` sous `CUSA01015` est conservée.

Cette configuration donne les privilèges à Kodi et VLC au démarrage via GoldHEN. Aucun appel syscall 500 supplémentaire dans leurs sources n’est nécessaire avec ce mode. Les autres applications ne chargent plus ce PRX tant que leur Title ID n’est pas ajouté. Le modèle exact est dans [plugins.ini.probe-test](config/plugins.ini.probe-test).

## Mesures et prochains tests

01.04 a confirmé des écarts d’accès USB, température `/dev/sbi`, TCP/80, chemins système et lecture brute du lecteur optique. 01.05 a confirmé en plus le bind mDNS/5353 différentiel et le marqueur UDF au secteur 256; ses compteurs de datagrammes ne sont pas une preuve de réponses protocolaires. Les résultats identiques ou non concluants ne sont pas repris comme écarts.

01.06 est compilé, transféré et lancé. Les rapports DNS/SSDP, UDF et `/user/app` ont été récupérés et sont archivés dans `docs/evidence/`. Les réponses mDNS et SSDP apparaissent dans les deux modes; l’accès à `/dev/cd0` et l’énumération de `/user/app` réussissent seulement avec PRX. Le catalogue des autres pistes, dont `sys_dynlib_dlsym`, `sceKernelDlsym` et `sceKernelLoadStartModule`, avec méthodes et statuts, est dans la [documentation des preuves](docs/privilege-access-evidence.md).

Les deux modes ont reçu des réponses SSDP valides. Les compteurs (18 contre 20) sont une variation d’un essai, pas un effet de privilège établi.

## État

- 🟢 PKG 01.06 OFF/ON compilés, `pkg_validate` réussi, SHA relu via FTP.- 🟢 PRX compilé par `make plugin`; le `.prx` final est local, non transféré.
- 🟢 Anciens PKG de sondes 01.04 et 01.05 retirés de `/data/pkg/`.
- 🟢 Rapports 01.02, 01.04 et 01.05 récupérés et archivés.
- 🟢 Rapports 01.06 OFF/ON récupérés et archivés; UDF et `/user/app` accessibles uniquement avec PRX dans ces essais.
- ⚪ Chargement dynamique PRX, écriture canari USB, JIT réel et pistes matériel/app restent dans le catalogue de test.
