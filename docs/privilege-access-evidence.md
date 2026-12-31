# Accès système : sandbox, PRX GoldHEN et preuves sur PS4

**Mis à jour : 2026-12-31 (Europe/Paris)**  
Cette page rassemble l’inventaire demandé pour Kodi/VLC et sépare les affirmations générales des résultats réellement observés sur cette PS4. « UID 0 » et « syscall 500 réussi » ne signifient pas que chaque API, périphérique ou opération est automatiquement disponible.

## Résumé des essais effectués

### Comparaison initiale Startup Off / Startup On, sans PRX de test

Les deux PKG ont été lancés avant la configuration du PRX expérimental. Dans ces rapports, les deux processus avaient UID/EUID/GID/EGID=1; `/mnt/usb0` et les chemins système testés étaient absents; les symboles de température n’étaient pas résolus. Cette comparaison ne permettait pas de savoir si le syscall 500 avait été exécuté.

- [Rapport initial Startup Off](evidence/2026-12-31-startup-off.log)
- [Rapport initial Startup On](evidence/2026-12-31-startup-on.log)

### PRX silencieux chargé dans Startup Off (GHPR00001)

Le test final du 31 décembre a lancé la sonde Startup Off avec le PRX GoldHEN en [default]. Le klog confirme que le loader a chargé le plugin, résolu plugin_load et terminé son appel avec le code 0; aucune chaîne de diagnostic propre au plugin n’est émise.

Le rapport de la sonde confirme UID/EUID/GID/EGID=0. Le témoin USB a été lu (63 octets); /user, /system_data, /system_data/priv/mms/app.db et /mnt/usb0 sont visibles par les opérations testées. /dev/sbi, /dev/icc_fan, /dev/cd0 et /dev/da0 réussissent stat/access/open en lecture seule. /dev/icc et /dev/ada0 restent absents. Les symboles CPU/SoC restent introuvables même dans ce contexte élevé; aucune fonction de température n’a été appelée.

La comparaison de packaging a aussi identifié l’artefact requis : envoyer le fichier final produit par create-fself (.prx). Le .oelf intermédiaire était rejeté par le Plugin Loader avec 0x80020008. Après transfert du .prx final, le klog confirme Loaded 1 plugin(s). Le fichier relu sur la PS4 est un PRX Orbis sans table de sections; les deux chaînes de diagnostic demandées sont absentes.

- [Klog de chargement du PRX silencieux](evidence/2026-12-31-plugin-off-klog.txt)
- [Rapport complet de la sonde Startup Off](evidence/2026-12-31-startup-off-plugin-default-final.log)

### Chargement automatique pour les autres titres

À la demande de l’utilisateur, plugins.ini a été remplacé par une entrée [default] pour le PRX. L’entrée préexistante de yt_adblock.prx pour CUSA01015 est conservée. La configuration a été relue par FTP et comparée octet par octet. Une copie antérieure est conservée sur la PS4 sous /data/GoldHEN/plugins.ini.backup-20261231-default-all.

Le test de la sonde GHPR00001 confirme le chargement du PRX et l’élévation du processus. L’utilisateur confirme également que d’autres applications démarrent avec les privilèges lorsque [default] est actif. Les Title IDs et klogs de ces applications ne sont pas joints individuellement ici; ce résultat est donc consigné comme validation utilisateur, sans prétendre qu’il couvre toutes les applications ou tous les sous-systèmes Orbis.

## Inventaire demandé : capacités et niveau de preuve

Légende : **✅ observé** sur la PS4 dans le contexte indiqué; **⚪ non testé**; **🟠 affirmation trop générale ou non étayée**.

| Catégorie | Fonction ou ressource | État sandbox / sans PRX | État avec le PRX et limites |
|---|---|---|---|
| Fichiers | USB monté sous `/mnt/usb0` | Le chemin était absent dans le rapport initial. | ✅ Visible; le fichier témoin a été lu dans GHPR00001. Cela ne démontre pas l’écriture libre sur toute la clé. |
| Fichiers | `/user`, `/user/app`, `/system_data`, `app.db` | Absents dans les rapports initiaux. | ✅ Les répertoires et le fichier `app.db` sont visibles par stat/readdir. Le contenu de la base n’a pas été lu et aucune écriture n’a été faite. |
| Fichiers | `/user/data/kodi`, espace persistant, limite de taille | ⚪ Pas essayé. La sonde ne démontre ni ce chemin précis, ni une capacité illimitée. | ⚪ Le chemin Kodi, les quotas, les droits d’écriture et la persistance restent à mesurer. |
| Fichiers | `/system`, `/system_ex`, remontage R/W | ⚪ Non testés. | ⚪ Aucun montage ou remount exécuté. UID 0 ne prouve pas qu’un remount Orbis réussit. |
| Fichiers | Données d’autres applis, `/user/app`, `/mnt/sandbox/pfsmnt` | Ces chemins étaient absents dans les rapports initiaux. | Leurs répertoires sont visibles dans le rapport PRX; aucun fichier d’une autre appli ni contenu PFS n’a été ouvert. L’accès complet aux jeux/données n’est pas démontré. |
| USB / périphériques | `/dev/ugen*`, `/dev/uhid*`, claviers, récepteurs IR/CEC | ⚪ Non testés. | ⚪ Non testés. Aucun accès brut aux périphériques USB n’a été tenté. |
| Lecteur optique / disques | `/dev/cd0`, DVD/BD, ISO, libdvdread/libdvdcss | Le nœud était absent dans le rapport initial. | ✅ `stat/open(O_RDONLY)` réussissent sur `/dev/cd0` dans le rapport PRX. Aucun ioctl, lecture de secteur, décodage ou test de disque n’a été fait; cela ne prouve pas la lecture DVD/Blu-ray. |
| Disques internes | `/dev/da0`, `/dev/ada0`, partitions brutes | Nœuds ciblés absents initialement. | `/dev/da0` s’ouvre en lecture seule; `/dev/ada0` reste absent. Aucun octet n’a été lu/écrit et aucune partition n’a été modifiée. |
| Température | `sceKernelGetCpuTemperature`, `sceKernelGetSocSensorTemperature` | ⚪ Le symbole n’a pas été résolu. | ⚪ Toujours pas qualifié. La sonde cherche les noms avec `dlsym` dans `RTLD_DEFAULT`, puis dans quelques modules `libkernel*.sprx`; elle ne les trouve pas et n’appelle donc pas les fonctions. |
| Température | IOCTL `/dev/sbi` | Non tenté. | Non tenté, même si le nœud s’ouvre en lecture seule. Les références communautaires donnent CPU `0x4004A501` et SoC `0xC008A502`; il faut vérifier la structure, les retours et le firmware avant d’en faire une sonde dédiée. |
| Ventilateur, ICC, LED, buzzer, alimentation | `/dev/icc_fan`, `/dev/icc`, ioctl, veille/extinction | Non testés. | `/dev/icc_fan` s’ouvre en lecture seule; `/dev/icc` reste absent. Aucun ioctl ni commande n’a été envoyé. Contrôle du ventilateur, LED, buzzer et alimentation non démontré. |
| Réseau | TCP/UDP sous 1024, par exemple bind sur 80 | ⚪ Aucun bind testé. La règle générique de FreeBSD ne suffit pas à prouver le comportement d’Orbis. | ⚪ Aucun bind testé. Ne pas conclure que tous les ports 1–65535 sont ouverts. |
| Réseau | mDNS 5353, SSDP/UPnP 1900, multicast, `getifaddrs` | ⚪ Non testés. | ⚪ Non testés. Aucun groupe multicast rejoint, aucune découverte envoyée. |
| Réseau | `SOCK_RAW`, ping ICMP, Wake-on-LAN, DNS externe | ⚪ Non testés. | ⚪ Non testés. Le PRX ne garantit ni socket raw ni résolution DNS; DNS dépend aussi de la configuration réseau de la console. |
| Réseau | SMB/NFS en espace utilisateur et montage noyau | ⚪ Kodi/VLC et les montages ne sont pas testés par cette sonde. | ⚪ L’accès USB ne démontre pas le montage SMB/NFS. Les clients en espace utilisateur et les montages système sont deux sujets distincts. |
| Code | `mmap(PROT_EXEC)`, JIT | 🟠 La sonde initiale a réussi RW puis `mprotect(PROT_READ|PROT_EXEC)` sans PRX. L’affirmation que cette transition est toujours bloquée en sandbox est contredite par cette observation. Aucun code généré n’a été exécuté. | Cette même transition n’est pas une preuve d’exécution JIT complète; aucun JIT n’a été lancé. |
| Code | Python Kodi, scripts, Lua | ⚪ Kodi et ses extensions ne sont pas testés ici. Python interprété n’a pas besoin de transformer chaque script en code natif exécutable. | ⚪ Le succès du syscall ne prouve pas le fonctionnement des extensions Python ou Lua. |
| Code | `.sprx` téléchargés et addons binaires Kodi | ⚪ Non testés. | Le PRX GoldHEN de cette expérience est chargé par le Plugin Loader, ce qui ne valide pas le chargeur d’addons Kodi. Compatibilité ABI, dépendances, exports et chemin de chargement restent à établir. |
| Code | FSELF / `create-fself` | Sans objet pour les tests de sandbox. | `create-fself` peut produire des fichiers SELF/PRX selon son mode de sortie; la conversion seule ne garantit pas qu’un addon Kodi sera accepté par `sceKernelLoadStartModule` ni compatible avec Kodi. |
| Symboles | `dlsym`, `sys_dynlib_dlsym`, bibliothèques privées | Seule la recherche des deux symboles de température a été tentée et elle a échoué dans les modules cherchés. | ⚪ Aucun test global de résolution de symboles, ni test de toutes les bibliothèques `libSce*`. |
| Processus | `ptrace`, mémoire d’autres apps, injection | ⚪ Non testés. | ⚪ Non testés. UID 0 n’est pas une preuve de lecture/écriture mémoire d’un autre processus. |
| Processus | `sysctl`, priorité/affinité CPU, lancement d’autres ELF/apps | Lecture de `kern.osrelease` réussie; `hw.ncpu` est mal formaté par la sonde. Les écritures et réglages d’ordonnancement ne sont pas testés. | ⚪ Aucun sysctl en écriture, changement de priorité/affinité, ni lancement d’autre processus. |
| Multimédia | `libSceVideodec2` et `libSceAjm` | Aucun appel dans la sonde de privilèges. | Aucun appel dans la sonde de privilèges. La sonde ne décode aucun flux. Une observation AVC matériel dans Kodi est un résultat distinct; HEVC, profils, modèle PS4 et codecs doivent être qualifiés dans Kodi/VLC. |
| Graphismes | GNM/GNMX, Mesa, Vulkan, Piglet, affichage | Aucun test graphique dans les sondes. | Aucun test graphique dans les sondes. L’élévation ne fournit pas à elle seule une couche OpenGL/Vulkan ou une intégration Kodi. |
| Média / stockage | DB SQLite, cache, jaquettes, sous-titres | Non testés dans Kodi. | La visibilité de `app.db` système ne prouve pas les droits de stockage de Kodi. DB/cache Kodi et persistance sont à valider dans le profil Kodi. |

### Rectifications à retenir

- **Vidéo et audio :** cette sonde n’appelle ni `libSceVideodec2` ni `libSceAjm`. Une sonde de privilèges ne mesure pas l’accélération vidéo/audio. Ne pas attribuer le décodage vidéo à AJM; les capacités exactes doivent être vérifiées dans les intégrations Orbis du projet.
- **Température :** le snippet fourni déclare les fonctions de `libkernel`; la sonde ne les a pas appelées, elle a seulement tenté de les résoudre dynamiquement. Son absence de symbole ne prouve pas un refus d’autorisation. Le test par fonction exportée et le test IOCTL sont à distinguer.
- **JIT :** la transition mémoire RW→RX a réussi dans le rapport sans PRX. La phrase « PROT_EXEC est bloqué en sandbox » ne décrit donc pas ce test; l’exécution réelle d’un buffer reste non testée.
- **Privilèges :** le PRX confirme UID 0 et des accès précis pour un processus où il est chargé. Cela ne signifie ni accès intégral à tous les chemins, ni contrôle garanti sur tous les sous-systèmes.
- **Kodi/VLC :** USB, température, lecteur optique, codecs, réseau, addons, stockage et affichage sont des axes séparés. Le succès du syscall ne suffit pas à les qualifier.
- **Méthode d’élévation :** ce test utilise le syscall 500 / commande 2 via le PRX GoldHEN. Il n’utilise pas libjbc.

### Autres capacités listées dans le texte joint

Ces éléments ont aussi été ajoutés à l’inventaire. Les détails d’AuthId/Caps, appels internes et nœuds matériels ci-dessous ne sont pas produits par nos mesures de la sonde; ils restent des pistes à vérifier, pas une description confirmée de tous les processus Orbis.

| Domaine | Capacité avancée mentionnée | État de preuve / correction |
|---|---|---|
| Credentials noyau | UID, ucred, sceAuthId, sceCaps | UID/EUID/GID/EGID=0 est observé avec le PRX. Les champs AuthId et sceCaps ne sont pas lus. UID 0 seul ne permet pas de déduire leur valeur, ni de prouver que toutes les vérifications noyau sont levées. |
| Appels système Sony | numéros >500, nmount, mdbg_call, chemins randomisés | Le test confirme seulement l’appel GoldHEN syscall 500/commande 2 et les effets lus par cette sonde. Aucun appel nmount, mdbg, syscall arbitraire ou accès à une table complète n’a été testé. « >500 donc débloqué » n’est pas établi. |
| PFS et systèmes de fichiers | nmount, images UFS/exFAT/ISO, archives PFS | Aucun montage n’a été fait. La visibilité du répertoire pfsmnt n’établit pas le déchiffrement ou le montage d’une image. |
| Mémoire physique | DirectMemory, mémoire contiguë, plages réservées, mode Neo | Non testé. Les tailles annoncées de quota et l’accès à la mémoire réservée ne sont pas validés pour le modèle, le firmware et le container de cette console. L’élévation ne permet pas de conclure à l’accès physique global. |
| GPU et registres | /dev/gc, /dev/dce, /dev/uvd, MMIO, Mesa/Vulkan, kexec | Non testés. Aucun de ces nœuds n’a été sondé. Ouvrir quelques autres nœuds /dev ne prouve pas l’accès MMIO, ni qu’un accès direct suffirait à porter Mesa/Vulkan ou Linux. |
| W^X / JIT | mmap RWX, mprotect RX, exécution de code généré | Le test existant fait mmap RW puis mprotect RX; il ne demande pas RWX simultanément et n’exécute pas de code. Il ne prouve donc ni la disponibilité complète du JIT, ni le blocage de toutes les formes de mémoire exécutable. |
| Audio bas niveau | /dev/dsp*, AudioOut, fréquence 48 kHz, passthrough DTS-HD/TrueHD | Aucun test de sortie audio, fréquence, bitstream ou nœud audio. Les canaux de jeu et le comportement de Kodi/VLC sont hors du périmètre de la sonde. |
| Sécurité / SAMU | /dev/sbl_srv, clés, signatures, déchiffrement PFS | Non testé. Aucune commande SAMU, clé ou archive chiffrée n’a été lue ou modifiée. |
| NVS / flash | /dev/nvs, /dev/sflash0, flags boot, UART, région console | Non testé. La sonde n’ouvre pas ces chemins. Aucune écriture de flash/NVS n’est faite; ces affirmations ne doivent pas être présentées comme capacité acquise. |
| Saves et trophées | libSceSaveData, sdimg/PFS, données de tous profils | Non testé. Aucun fichier de sauvegarde ou trophée n’a été consulté. Le résultat ne permet pas de conclure à l’accès à tous les comptes ou jeux. |
| Bluetooth | /dev/bt, libSceBt, appairage et périphériques tiers | Non testé. La sonde n’ouvre pas de périphérique Bluetooth. Le comportement de DS4 et l’accès brut à d’autres contrôleurs restent à mesurer. |
| Interface réseau bas niveau | pf, ioctl sockets, promiscuité, capture, IPv6 | Non testé. Aucun socket brut, ioctl réseau, capture ou réglage IPv6 n’a été effectué. |
| Interfaces virtuelles | tun/tap, VPN WireGuard/OpenVPN | Non testé. L’accès à l’USB et l’UID 0 ne prouvent pas la création d’interfaces ou le fonctionnement d’un VPN. |
| Notifications | sceKernelSendNotificationRequest, icône personnalisée | Non testé par cette sonde. La disponibilité, les paramètres d’icône et les règles selon contexte de processus restent à vérifier séparément. |
| ShellUI / injection | ptrace, injection PRX dans SceShellUI, menus système | Non testé. Le PRX chargé par le Plugin Loader dans une application n’est pas une preuve d’injection dans ShellUI. Aucun accès mémoire d’un autre processus. |
| IPC et services système | commandes à SceShellCore/SceSysCore, arrêt d’app, relance ShellUI | Non testé. Aucun IPC privilégié, fermeture forcée d’app ou redémarrage du shell n’a été tenté. |
| Installation PKG | libSceAppInstUtil, installation silencieuse en arrière-plan | Non testé. L’accès à des chemins de fichiers ne prouve pas que l’API système d’installation est appelable depuis l’app. |
| Priorités / affinité | ordonnanceur, cœurs supplémentaires | Non testé. Aucun réglage de priorité ou masque CPU n’a été fait; le nombre de cœurs accessibles ne se déduit pas de UID 0. |
| Bases de données système | app.db, notification.db, ajout d’icônes/raccourcis | app.db est visible par stat avec le PRX, mais la sonde ne lit ni ne modifie son contenu. notification.db et toute modification de ShellUI restent non testées. |
| Notifications et veille | maintien écran allumé, extinction, veille | Non testé. Aucun appel de gestion d’alimentation n’a été effectué. |
| Décodage et affichage | libSceVideodec2, GNM/GNMX, Piglet, Vulkan | Hors de cette sonde. Aucun verdict sandbox/PRX sur ces bibliothèques. La lecture AVC matérielle déjà observée dans Kodi doit rester dans la grille de tests multimédia, séparée des privilèges. |

Le document ne reprend donc pas les valeurs présentées comme certaines dans le texte joint (AuthId précis, caps à `0xffff...`, quotas mémoire, nœuds GPU, ports, limites audio, etc.) sans résultat source/console correspondant. Elles sont répertoriées ici avec leur statut réel pour éviter de les confondre avec l’accès USB et UID 0 déjà observés.
\n## Source et suivi

- [Plugin Loader GoldHEN : configuration `[default]` et sections Title ID](https://github.com/GoldHEN/GoldHEN_Plugins_Repository)
- [OpenOrbis create-fself : sorties eboot et PRX](https://github.com/OpenOrbis/create-fself)
- [IOCTL PS4 : références communautaires pour `/dev/sbi`](https://www.psdevwiki.com/ps4/IOCTL)
- [Kodi : extensions binaires](https://github.com/xbmc/xbmc/blob/master/docs/README.Linux.md)
- [Kodi : types d’extensions](https://kodi.wiki/view/About_Add-ons)
- [FreeBSD Handbook : ports réservés (comportement FreeBSD générique, pas preuve Orbis)](https://docs.freebsd.org/en/books/handbook/network-servers/)

Les sources communautaires et documents génériques ne remplacent pas une mesure sur la PS4. Les fonctions marquées « non testé » restent ouvertes jusqu’à l’ajout d’une sonde ciblée et d’un résultat console.
