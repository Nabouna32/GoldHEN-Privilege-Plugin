# Accès système et résultats des sondes

**Mis à jour : 2026-12-31 (Europe/Paris)**  
Cette page sépare les résultats observés sur la PS4 des hypothèses générales sur Orbis. Les deux rapports bruts sont conservés dans le même dossier.

## Comparaison de base Startup Off/On

Ces deux premiers rapports ont été recueillis avant le chargement du PRX expérimental. Ils restent identiques sur les mesures importantes : UID/EUID/GID/EGID à 1, chemins USB invisibles, nœuds ciblés absents et symboles de température non résolus. Cette comparaison seule ne permettait pas de savoir si le syscall 500 s’exécutait.

## Essai du PRX sur Startup Off

Lors du premier essai, le PRX `/data/GoldHEN/plugins/gh_auto_jailbreak.prx` était associé au Title ID `GHPR00001`. À la demande de l’utilisateur, la configuration PS4 a ensuite été vérifiée et remplacée par une entrée `[default]` pour que GoldHEN tente de charger ce PRX au lancement de chaque titre pris en charge. La sauvegarde antérieure est conservée sur la console sous `/data/GoldHEN/plugins.ini.backup-20261231-default-all`. L’entrée existante `yt_adblock.prx` de CUSA01015 a été préservée. Le klog du lancement confirme le chargement et l’exécution du hook :

```text
[GoldHEN] <Plugins Loader> Started successfully
Section is TitleID [GHPR00001]
[GoldHEN] <Plugins Loader> Loaded Plugin /data/GoldHEN/plugins/gh_auto_jailbreak.prx
[GoldHEN] <Plugins Loader> Starting plugin...
[gh_auto_jailbreak] SDK=0xffffffff jailbreak_rc=0
[GoldHEN] <Plugins Loader> plugin_load exit successful 0x00000000
[GoldHEN] <Plugins Loader> Loaded 1 plugin(s)
GH-PROBE goldhen_startup_off: uid=0 euid=0; see /data/gh_probe_startup_off.txt
```

Le rapport Off relu après ce lancement indique `uid=0 euid=0 gid=0 egid=0`. Il voit désormais `/mnt`, `/mnt/usb0`, `/user`, `/system_data` et plusieurs nœuds de `/dev`; le témoin `/mnt/usb0/probe_result_normal.txt` est lisible. Le syscall du PRX a donc retourné 0 et a changé l’état observable de la sonde. **Le PRX fonctionne pour ce test sur GHPR00001.**

Le rapport contient encore `/app0` et `/savedata0` comme absents et quelques nœuds `/dev` ciblés restent absents. Cela n’annule pas les résultats positifs : la visibilité des chemins dépend du contexte de montage du processus et chaque nœud doit être interprété individuellement. Les températures restent non testées, car les symboles cherchés ne sont pas résolus. `SDK=0xffffffff` est la valeur rapportée par le plugin sur ce firmware; le retour de jailbreak `0` et les effets mesurés sont les preuves pertinentes ici.

### Journaux

- [Rapport Startup Off sans PRX](evidence/2026-12-31-startup-off.log)
- [Rapport Startup On sans PRX](evidence/2026-12-31-startup-on.log)
- [Extrait klog du chargement et du résultat PRX](evidence/2026-12-31-plugin-off-klog.txt)
- Rapport courant : `/data/gh_probe_startup_off.txt` sur la PS4

## Ce que ces résultats disent des capacités

| Sujet | État actuel |
|---|---|
| USB via /mnt/usbN | Témoin valable; inaccessible dans les deux lancements relevés. Un homebrew indépendant documente cette différence attendue, ce qui rend le résultat On particulièrement utile à diagnostiquer. |
| Température CPU/SoC | Non qualifiée. La sonde a seulement cherché deux noms via dlsym dans RTLD_DEFAULT puis libkernel*.sprx; elle ne les a pas trouvés. Elle n’a pas appelé ioctl sur /dev/sbi. |
| /user, /system_data, données PFS | Tous les chemins essayés donnent ENOENT dans ces rapports. Aucun contenu n’a été lu. |
| Nœuds matériels et disques | Sans PRX, les noms ciblés étaient absents. Avec PRX, stat/open réussissent pour /dev/sbi, /dev/icc_fan, /dev/cd0 et /dev/da0; /dev/icc et /dev/ada0 restent absents. Aucun ioctl ni lecture de disque n’a été effectué. |
| Réseau : ports <1024, mDNS 5353, SSDP 1900, getifaddrs, DNS, SOCK_RAW | Non testés. Ne pas conclure que GoldHEN ouvre ou filtre ces capacités sans sondes réseau dédiées sur Orbis. |
| JIT et Python Kodi | mmap RW puis mprotect RX réussit déjà dans les rapports sans PRX. Cela contredit l’affirmation générale que PROT_EXEC serait nécessairement bloqué en sandbox sur ce test. Python Kodi n’a pas été testé. |
| Extensions binaires Kodi | Non testées ici. Kodi distingue les extensions Python et les extensions natives binaires; un binaire Orbis doit correspondre à l’ABI et au chargeur du port Kodi. create-fself peut produire un exécutable ou une bibliothèque PRX, mais cela ne démontre pas à lui seul qu’un module téléchargé sera accepté par Kodi. |
| DVD/Blu-ray | Non testés. L’accès brut au lecteur n’est pas établi par ces rapports; le décodage, les formats de disque et les protections du contenu restent des sujets distincts. |
| Extinction, veille, montage en écriture, ptrace | Non testés. Ces appels changent l’état du système ou d’autres processus et ne font pas partie du témoin de lecture seule. |
| Décodage vidéo et affichage Kodi/VLC | Pas déduit de l’élévation. Le support matériel et le backend graphique demandent des intégrations Orbis propres au port. |

## Suite de diagnostic utile

Pour compléter la qualification, corriger le formatage de `hw.ncpu`, puis ajouter des sondes isolées pour les températures et les sockets multicast. L’accès USB, l’identité UID 0 et l’exécution du syscall 500 sont maintenant confirmés pour ce lancement Off avec le PRX. Le PKG Startup On n’a pas été relancé dans cette session et n’est pas requis pour confirmer ce résultat.

## Portée exacte et corrections techniques

### Vidéo, audio et températures

Cette sonde ne charge ni `libSceVideodec2` ni `libSceAjm`. Elle ne décode aucun média : elle mesure l’identité du processus et quelques accès système. Le rôle et les formats exposés par les bibliothèques de décodage vidéo/audio doivent être vérifiés dans le port Kodi/VLC et sur le modèle/firmware; ils ne se déduisent pas du test du syscall 500. Un décodage AVC matériel observé dans Kodi est un résultat distinct.

Pour la température, le code actuel tente de résoudre `sceKernelGetCpuTemperature` et `sceKernelGetSocSensorTemperature` avec `dlsym` dans `RTLD_DEFAULT`, puis dans `libkernel.sprx`, `libkernel_web.sprx` et `libkernel_sys.sprx`. Il ne trouve pas ces symboles et n’appelle donc aucune fonction de capteur. Il n’essaie pas non plus les IOCTL documentés pour `/dev/sbi` (CPU `0x4004A501`, SoC `0xC008A502`). La mesure de température de cette sonde est donc **mal qualifiée et à refaire**; le résultat ne prouve pas que le capteur est interdit, ni accessible. Aucun ioctl matériel n’a été envoyé.

### Ce que l’essai PRX confirme, et ce qu’il ne confirme pas

Le PRX s’est chargé dans le processus `GHPR00001`, a journalisé `jailbreak_rc=0`, et la sonde a constaté UID/EUID/GID/EGID=0, l’accès au montage USB et la lecture du témoin. Il a aussi rendu visibles `/user` et `/system_data`. C’est une preuve concrète que **ce PRX, chargé dans ce titre, applique le syscall 500 au processus testé**.

Cela ne signifie pas que GoldHEN modifie globalement tous les processus de la console, que tous les chemins sont accessibles, ou que chaque opération réussit. La même sonde rapporte encore `/app0` absent dans cette vue. Ouvrir un nœud avec `O_RDONLY` ne prouve ni que son protocole ioctl fonctionne, ni qu’un DVD/BD peut être extrait, ni que l’écriture est possible.

Le PKG Off n’a pas de constructeur GoldHEN startup intégré, mais le PRX est chargé par le Plugin Loader avant l’entrée de la sonde et exécute lui-même le syscall. Ainsi, une application n’a pas besoin d’être recompilée avec le constructeur du PS4-Kit pour bénéficier de cet effet **si** le Plugin Loader GoldHEN est activé, si le PRX est chargé pour son Title ID ou depuis `[default]`, et si son initialisation réussit dans ce processus. La PS4 a maintenant une entrée `[default]`, donc le loader tentera de charger le PRX pour chaque titre pris en charge au prochain lancement. Le succès est confirmé pour `GHPR00001`; le chargement effectif dans d’autres titres reste à confirmer par leurs klogs. Le loader officiel documente `[default]` pour tous les titres et recommande les sections par Title ID pour limiter le périmètre.

### Matrice de qualification des affirmations fournies

| Domaine | État selon les preuves disponibles |
|---|---|
| USB monté sous `/mnt/usb0` | Confirmé visible et lisible dans la sonde avec PRX; invisible sans PRX dans le rapport de base. |
| `/user`, `/system_data`, base `app.db` | Confirmés visibles avec PRX. La portée en lecture/écriture et l’accès à tous les fichiers ne sont pas mesurés. |
| Lecteur `/dev/cd0`, disque `/dev/da0` | Le nœud s’ouvre en lecture seule avec PRX; aucune lecture de secteurs ni compatibilité DVD/Blu-ray testée. |
| Montage SMB/NFS, USB brut, `/dev/ugen*`, `/dev/uhid*`, HDMI-CEC | Non testés. Le parcours de montage système et le support applicatif restent à vérifier. |
| `.sprx` téléchargé, `sceKernelLoadStartModule`, addons Kodi | Non testés. Le PRX GoldHEN lui-même se charge via le Plugin Loader, ce qui ne valide pas l’ABI des addons Kodi. FSELF est un format de sortie pris en charge par `create-fself`, mais il ne garantit pas à lui seul compatibilité, dépendances, export requis ni acceptation par Kodi. |
| `mmap(PROT_EXEC)` / JIT | RW→RX a réussi dans les sondes de base sans PRX. L’affirmation « bloqué sans privilège » est fausse pour cette opération observée. L’exécution de code généré n’a pas été testée. |
| `dlsym` de toutes les bibliothèques privées | Non testé. Seule la recherche de deux symboles de température dans trois modules libkernel a été tentée. |
| Ports <1024, mDNS, SSDP, multicast, sockets raw, Wake-on-LAN | Non testés. Les comportements BSD génériques ne suffisent pas à établir les règles d’Orbis/GoldHEN. |
| Ventilateur, ICC, LED, buzzer, veille, alimentation | Non testés; aucun ioctl ni commande matérielle n’a été envoyé. |
| `ptrace`, mémoire d’autres processus, sysctl en écriture, partitions brutes | Non testés. UID 0 ne constitue pas un résultat de test pour ces opérations. |
| `libSceVideodec2` et `libSceAjm` | Aucun appel dans cette sonde. Le décodage matériel est indépendant du test d’élévation et doit être qualifié dans Kodi/VLC. |

## Sources de référence

- [OrbisDesk : sonde /mnt et commande GoldHEN 500/2](https://git.tankantswebhosting.com/Seth/OrbisDesk/src/commit/10066db1a6dc7d65020450e94d6c2134bcc6f1f0/native/mnt_probe.c)
- [FreeBSD Handbook : ports réservés](https://docs.freebsd.org/en/books/handbook/network-servers/)
- [OpenOrbis : create-fself produit eboot et bibliothèques PRX](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain#tools)
- [Kodi : compilation des extensions binaires](https://github.com/xbmc/xbmc/blob/master/docs/README.Linux.md)
- [Kodi : différences entre extensions Python et binaires](https://kodi.wiki/view/About_Add-ons)
- [PS4 Temperature : lecture de la température APU](https://www.gamebrew.org/wiki/PS4_Temperature)
- [Signalement GoldHEN sur la surveillance des capteurs](https://github.com/GoldHEN/GoldHEN/issues/318)

Les sources externes décrivent des API ou des comportements de plateformes en général; elles ne remplacent pas la preuve fournie par les deux rapports de cette PS4.
