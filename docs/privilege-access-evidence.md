# Accès système et résultats des sondes

**Mis à jour : 2026-12-31 (Europe/Paris)**  
Cette page sépare les résultats observés sur la PS4 des hypothèses générales sur Orbis. Les deux rapports bruts sont conservés dans le même dossier.

## Résultat des sondes Startup Off/On

Les PKG utilisent la même sonde; seul le runtime PS4-Kit diffère par le flag GoldHEN startup. La clé USB est le témoin principal.

| Mesure | Startup Off | Startup On | Lecture |
|---|---|---|---|
| UID / EUID / GID / EGID | 1 / 1 / 1 / 1 | 1 / 1 / 1 / 1 | Aucun changement d’identité visible |
| /app0, /data | accessibles | accessibles | Chemins témoins accessibles dans les deux modes |
| /mnt et /mnt/usb0–7 | ENOENT (2) | ENOENT (2) | Le montage USB n’est pas visible dans les deux rapports |
| Témoin /mnt/usb0/probe_result_normal.txt | ENOENT (2) | ENOENT (2) | Pas de lecture USB possible dans les deux modes |
| /user, /system_data, pfsmnt | ENOENT (2) | ENOENT (2) | Aucun accès visible par ces chemins |
| Nœuds /dev testés | stat/open ENOENT (2) | stat/open ENOENT (2) | Les noms testés ne sont pas présents dans la vue du processus |
| Température CPU / SoC | symbole introuvable | symbole introuvable | L’API n’a pas été appelée; ce test ne dit rien sur son autorisation |
| kern.osrelease | succès, valeur 0.0-prototype | succès, valeur 0.0-prototype | Lecture sysctl observée |
| hw.ncpu | valeur binaire affichée comme caractère | valeur binaire affichée comme caractère | Sortie mal formatée; aucune conclusion sur le nombre de cœurs |
| mmap RW → mprotect RX | succès | succès | Transition autorisée dans les deux modes; aucun code exécuté |

Le constructeur GoldHEN startup apparaît dans l’ELF On et n’apparaît pas dans l’ELF Off. Cela vérifie la liaison du runtime, pas l’exécution du constructeur ni le retour du syscall 500. Les rapports montrent qu’On n’a produit **aucune différence observable** sur l’USB, l’identité et les chemins examinés. La cause reste à isoler : le constructeur peut ne pas s’exécuter, ou le syscall peut échouer. Le code retour et l’errno du constructeur ne sont pas exposés dans ces rapports.

La sonde parcourt /dev et compte 51 entrées, mais ne relève pas leurs noms. Pour les six chemins ciblés, stat et open renvoient ENOENT; access renvoie EACCES. Comme le chemin est déjà absent selon stat, EACCES ne prouve pas qu’un nœud matériel existe et soit simplement protégé.

### Journaux bruts

- [Rapport Startup Off](evidence/2026-12-31-startup-off.log)
- [Rapport Startup On](evidence/2026-12-31-startup-on.log)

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

Pour comprendre pourquoi On reste identique à Off, la prochaine sonde doit exposer le résultat et l’errno de l’appel syscall 500 effectué par le constructeur PS4-Kit. Pour le réseau, un lot séparé devra relever les retours de bind sur 80 et 8080, l’adhésion multicast sur 5353 et 1900, ainsi que getifaddrs, sans envoyer de trafic applicatif.

## Sources de référence

- [OrbisDesk : sonde /mnt et commande GoldHEN 500/2](https://git.tankantswebhosting.com/Seth/OrbisDesk/src/commit/10066db1a6dc7d65020450e94d6c2134bcc6f1f0/native/mnt_probe.c)
- [FreeBSD Handbook : ports réservés](https://docs.freebsd.org/en/books/handbook/network-servers/)
- [OpenOrbis : create-fself produit eboot et bibliothèques PRX](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain#tools)
- [Kodi : compilation des extensions binaires](https://github.com/xbmc/xbmc/blob/master/docs/README.Linux.md)
- [Kodi : différences entre extensions Python et binaires](https://kodi.wiki/view/About_Add-ons)
- [PS4 Temperature : lecture de la température APU](https://www.gamebrew.org/wiki/PS4_Temperature)
- [Signalement GoldHEN sur la surveillance des capteurs](https://github.com/GoldHEN/GoldHEN/issues/318)

Les sources externes décrivent des API ou des comportements de plateformes en général; elles ne remplacent pas la preuve fournie par les deux rapports de cette PS4.
