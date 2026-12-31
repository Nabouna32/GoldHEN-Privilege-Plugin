# Accès système et résultats des sondes

**Mis à jour : 2026-12-31 (Europe/Paris)**  
Cette page sépare les résultats observés sur la PS4 des hypothèses générales sur Orbis. Les deux rapports bruts sont conservés dans le même dossier.

## Comparaison de base Startup Off/On

Ces deux premiers rapports ont été recueillis avant le chargement du PRX expérimental. Ils restent identiques sur les mesures importantes : UID/EUID/GID/EGID à 1, chemins USB invisibles, nœuds ciblés absents et symboles de température non résolus. Cette comparaison seule ne permettait pas de savoir si le syscall 500 s’exécutait.

## Essai du PRX sur Startup Off

Le PRX `/data/GoldHEN/plugins/gh_auto_jailbreak.prx` a été associé au Title ID `GHPR00001` dans `/data/GoldHEN/plugins.ini`. Le klog du lancement confirme le chargement et l’exécution du hook :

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
| Température CPU/SoC | Non qualifiée : sceKernelGetCpuTemperature et sceKernelGetSocSensorTemperature n’ont pas été résolues dans les modules cherchés. Les homebrews PS4 savent afficher la température APU, mais l’API utilisée ici doit encore être identifiée pour cet export et ce firmware. |
| /user, /system_data, données PFS | Tous les chemins essayés donnent ENOENT dans ces rapports. Aucun contenu n’a été lu. |
| Nœuds matériels et disques | Les chemins ciblés (/dev/sbi, /dev/icc_fan, /dev/icc, /dev/cd0, /dev/da0, /dev/ada0) ne sont pas visibles. Aucun ioctl, changement de ventilateur, lecture de secteur ni écriture de partition n’a été effectué. |
| Ports réservés, HTTP 80, mDNS 5353, SSDP 1900 | Non testés par cette sonde. FreeBSD réserve en général les ports sous 1024 aux processus privilégiés, mais la règle précise et les filtres de sockets d’Orbis doivent être mesurés. Les sockets multicast, getifaddrs, DNS et les sockets raw n’ont pas été testés. |
| Python Kodi | Ces rapports ne testent pas Kodi. L’interpréteur Python exécute des scripts comme données interprétées; le résultat mmap RW→RX ne prouve ni ne conditionne à lui seul l’exécution des extensions Python. |
| Extensions binaires Kodi | Non testées ici. Kodi distingue les extensions Python et les extensions natives binaires; un binaire Orbis doit correspondre à l’ABI et au chargeur du port Kodi. create-fself peut produire un exécutable ou une bibliothèque PRX, mais cela ne démontre pas à lui seul qu’un module téléchargé sera accepté par Kodi. |
| DVD/Blu-ray | Non testés. L’accès brut au lecteur n’est pas établi par ces rapports; le décodage, les formats de disque et les protections du contenu restent des sujets distincts. |
| Extinction, veille, montage en écriture, ptrace | Non testés. Ces appels changent l’état du système ou d’autres processus et ne font pas partie du témoin de lecture seule. |
| Décodage vidéo et affichage Kodi/VLC | Pas déduit de l’élévation. Le support matériel et le backend graphique demandent des intégrations Orbis propres au port. |

## Suite de diagnostic utile

Pour compléter la qualification, corriger le formatage de `hw.ncpu`, puis ajouter des sondes isolées pour les températures et les sockets multicast. L’accès USB, l’identité UID 0 et l’exécution du syscall 500 sont maintenant confirmés pour ce lancement Off avec le PRX. Le PKG Startup On n’a pas été relancé dans cette session et n’est pas requis pour confirmer ce résultat.

## Sources de référence

- [OrbisDesk : sonde /mnt et commande GoldHEN 500/2](https://git.tankantswebhosting.com/Seth/OrbisDesk/src/commit/10066db1a6dc7d65020450e94d6c2134bcc6f1f0/native/mnt_probe.c)
- [FreeBSD Handbook : ports réservés](https://docs.freebsd.org/en/books/handbook/network-servers/)
- [OpenOrbis : create-fself produit eboot et bibliothèques PRX](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain#tools)
- [Kodi : compilation des extensions binaires](https://github.com/xbmc/xbmc/blob/master/docs/README.Linux.md)
- [Kodi : différences entre extensions Python et binaires](https://kodi.wiki/view/About_Add-ons)
- [PS4 Temperature : lecture de la température APU](https://www.gamebrew.org/wiki/PS4_Temperature)
- [Signalement GoldHEN sur la surveillance des capteurs](https://github.com/GoldHEN/GoldHEN/issues/318)

Les sources externes décrivent des API ou des comportements de plateformes en général; elles ne remplacent pas la preuve fournie par les deux rapports de cette PS4.
