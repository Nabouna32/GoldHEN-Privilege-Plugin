# Accès système : sandbox, PRX GoldHEN et preuves sur PS4

**Mis à jour : 2027-01-01 (Europe/Paris)**
Cette page rassemble l’inventaire demandé pour Kodi/VLC et sépare les affirmations générales des résultats réellement observés sur cette PS4. « UID 0 » et « syscall 500 réussi » ne signifient pas que chaque API, périphérique ou opération est automatiquement disponible.

## Résumé des essais effectués

### Comparaison initiale Startup Off / Startup On, sans PRX de test

Les deux PKG ont été lancés avant la configuration du PRX expérimental. Dans ces rapports, les deux processus avaient UID/EUID/GID/EGID=1; `/mnt/usb0` et les chemins système testés étaient absents; les symboles de température n’étaient pas résolus. Cette comparaison ne permettait pas de savoir si le syscall 500 avait été exécuté.

- [Rapport initial Startup Off](evidence/2026-12-31-startup-off.log)
- [Rapport initial Startup On](evidence/2026-12-31-startup-on.log)

### Preuve historique du PRX chargé depuis [default]

Le test final du 31 décembre a lancé la sonde Startup Off avec le PRX GoldHEN en [default]. Le klog confirme que le loader a chargé le plugin, résolu plugin_load et terminé son appel avec le code 0; aucune chaîne de diagnostic propre au plugin n’est émise.

Le rapport de la sonde confirme UID/EUID/GID/EGID=0. Le témoin USB a été lu (63 octets); /user, /system_data, /system_data/priv/mms/app.db et /mnt/usb0 sont visibles par les opérations testées. /dev/sbi, /dev/icc_fan, /dev/cd0 et /dev/da0 réussissent stat/access/open en lecture seule. /dev/icc et /dev/ada0 restent absents. Les symboles CPU/SoC restent introuvables même dans ce contexte élevé; aucune fonction de température n’a été appelée.

La comparaison de packaging a aussi identifié l’artefact requis : envoyer le fichier final produit par create-fself (.prx). Le .oelf intermédiaire était rejeté par le Plugin Loader avec 0x80020008. Après transfert du .prx final, le klog confirme Loaded 1 plugin(s). Le fichier relu sur la PS4 est un PRX Orbis sans table de sections; les deux chaînes de diagnostic demandées sont absentes.

- [Klog de chargement du PRX silencieux](evidence/2026-12-31-plugin-off-klog.txt)
- [Rapport complet de la sonde Startup Off](evidence/2026-12-31-startup-off-plugin-default-final.log)

### Configuration courante par Title ID

La configuration précédente plaçait le PRX sous [default] et a confirmé le chargement dans GHPR00001 ainsi que dans d’autres applications. Pour comparer une sonde avec et sans PRX, cette section globale a été retirée. Le fichier actif contient maintenant des sections exactes pour GHPR00002, KODI02200 et VLCP03024; GHPR00001 n’a aucune entrée de chargement. L’entrée préexistante de yt_adblock.prx pour CUSA01015 reste présente.

Le fichier a été sauvegardé sur la console puis relu après remplacement. Sa copie de retour arrière est /data/GoldHEN/plugins.ini.backup-privilege-probes-20261231-01. Le même exemple versionné est disponible dans [config/plugins.ini.probe-test](../config/plugins.ini.probe-test).

Kodi et VLC obtiennent le PRX au démarrage par leur Title ID. Le mode choisi n’ajoute pas d’appel au syscall 500 dans les sources des applications; le Plugin Loader injecte le PRX avant le démarrage du processus. Les autres applications ne sont plus ciblées par ce PRX tant que leur Title ID n’est pas ajouté.

### Sondes jumelles reconstruites en 01.02

Les deux PKG ont été recompilés avec le même export runtime PS4-Kit actuel et sans initialisation GoldHEN dans le binaire. GHPR00001 est le témoin sans entrée PRX; GHPR00002 reçoit le PRX dans sa section Title ID. Les PKG ont passé pkg_validate et ont été transférés vers /data/pkg. SHA-256 relu après transfert :

| PKG | SHA-256 |
|---|---|
| GHPR00001-privileges-off-01.02.pkg | 3831bffd462cf390c4ed0099dd43308cfa96771fe730731245d41a1a155c8686 |
| GHPR00002-privileges-on-01.02.pkg | 73b5e3359a82d463f6cd4f5533b47223c726259131efce7b71f32d922768b4f6 |

La nouvelle sonde tente les symboles de température puis les IOCTL non mutateurs de /dev/sbi (CPU 0x4004A501; SoC 0xC008A502, IDs bornés à 0–15). Elle corrige aussi la lecture de hw.ncpu, énumère uniquement nom/famille des interfaces, tente bind TCP/80, rejoint temporairement les groupes multicast mDNS/SSDP et ouvre un socket raw ICMP sans émettre de paquet. Le rapport complet est écrit dans /data ou, pour le témoin sandbox, /savedata0; il est également copié vers stdout pour klog.

### Résultats réels des sondes 01.02 (1er janvier)

Les deux nouveaux PKG ont été lancés et leurs rapports récupérés par FTP depuis `/data` :

- [Rapport GHPR00001 sans PRX](evidence/2027-01-01-privileges-off.log)
- [Rapport GHPR00002 avec PRX](evidence/2027-01-01-privileges-on.log)

| Vérification | GHPR00001 sans PRX | GHPR00002 avec PRX |
|---|---|---|
| UID/EUID/GID/EGID | `1/1/1/1` | `0/0/0/0` |
| Chemins `/user`, `/system_data`, `/system`, `/system_ex`, `/mnt/usb0` | absents (`ENOENT`) | visibles; `/mnt/usb0` listé |
| Témoin USB | absent | lecture réussie (63 octets) |
| `/dev/sbi` et température | `/dev/sbi` absent; pas de lecture | CPU `63 °C`; IOCTL SoC réussi pour IDs 0–15, valeurs observées `55–63 °C` |
| `bind()` TCP port 80 | refusé `EACCES` | réussi |
| mDNS UDP 5353 | bind refusé `EACCES`; join retourné 0 | bind `EADDRINUSE` (port déjà occupé); join retourné 0 |
| SSDP UDP 1900 | bind et join réussis | bind et join réussis |
| Socket raw ICMP | création réussie | création réussie |
| `getifaddrs()` | `ENOTSUP` | `ENOTSUP` |
| Transition mémoire RW→RX | réussie, aucun code exécuté | réussie, aucun code exécuté |

Le contraste UID, chemins, témoin USB, `/dev/sbi`, lectures de température et bind TCP/80 confirme l’effet du PRX pour ces opérations testées. La sonde ne prouve pas l’accès universel à tous les sous-systèmes. Le bind mDNS `EADDRINUSE` avec PRX est ambigu car un service occupe déjà le port; l’adhésion multicast renvoyant 0 ne prouve pas à elle seule une découverte fonctionnelle. Les sockets raw ICMP et la transition RW→RX réussissent dans les deux modes. Les symboles de température restent introuvables dans les deux modes; c’est l’IOCTL `/dev/sbi` qui fournit ici les valeurs. Aucun paquet réseau n’a été envoyé et aucun code JIT exécuté.

### Nouvelle matrice de tests 01.04 (en attente de lancement)

Les deux nouveaux PKG 01.04 ont été reconstruits à partir du même export runtime PS4-Kit, validés par `pkg_validate` et transférés. Ils utilisent des noms de rapports distincts afin de conserver les preuves 01.02 :

| PKG sur la console | Rapport attendu | SHA-256 |
|---|---|---|
| `GHPR00001-privileges-off-01.04.pkg` | `/data/gh_probe_privileges_off_v104.txt` ou `/savedata0/gh_probe_privileges_off_v104.txt` | `ada04a7ead8be7cb998e19ff1a972225f95a96c8d5b0a49cff3dfb8a9bb1dfcd` |
| `GHPR00002-privileges-on-01.04.pkg` | `/data/gh_probe_privileges_on_v104.txt` ou `/savedata0/gh_probe_privileges_on_v104.txt` | `4b1a1db6a7c176183e9d79ec663c9884668d2713bca715027098a2c4c215fdaf` |

Tests ajoutés :

- `lstat()` sur les chemins sondés (type du lien, mode et inode), `fstat()` après ouverture de périphériques et du témoin USB; ouverture/lecture d’un octet de `app.db`, sans journaliser son contenu.
- Lecture d’un bloc de 2048 octets à l’offset 0 de `/dev/cd0`, sans afficher ni sauvegarder les données. Cela teste une lecture brute, pas la lecture d’un DVD vidéo, le décodage MPEG-2 ou les menus.
- Détection de `/dev/bt`, `/dev/wlanbt`, `ugen*` et `uhid*`; tentative de chargement de `libSceBluetoothHid.sprx` et résolution de trois symboles, sans les appeler. Cela ne teste pas le scan Bluetooth, l’appairage ni les périphériques.
- Nouvelle tentative mDNS avec `SO_REUSEADDR` et `SO_REUSEPORT`; si bind et join réussissent, attente passive de 250 ms pour voir si un datagramme arrive. Aucun trafic n’est émis.

Les PKG sont déposés dans `/data/pkg`; les versions 01.02 et 01.03 de ces sondes ont été retirées. Les résultats 01.04 restent à collecter après installation et lancement.

## Inventaire demandé : capacités et niveau de preuve

Légende : **✅ observé** sur la PS4 dans le contexte indiqué; **⚪ non testé**; **🟠 affirmation trop générale ou non étayée**.

| Catégorie | Fonction ou ressource | État sandbox / sans PRX | État avec le PRX et limites |
|---|---|---|---|
| Fichiers | USB monté sous `/mnt/usb0` | Le chemin était absent dans le rapport initial. | ✅ Visible; le fichier témoin a été lu dans GHPR00001. Cela ne démontre pas l’écriture libre sur toute la clé. |
| Fichiers | `/user`, `/user/app`, `/system_data`, `app.db` | Absents dans les rapports initiaux. | ✅ Les répertoires et le fichier `app.db` sont visibles par stat/readdir. Le contenu de la base n’a pas été lu et aucune écriture n’a été faite. |
| Fichiers | `/user/data/kodi`, espace persistant, limite de taille | ⚪ Pas essayé. La sonde ne démontre ni ce chemin précis, ni une capacité illimitée. | ⚪ Le chemin Kodi, les quotas, les droits d’écriture et la persistance restent à mesurer. |
| Fichiers | `/system`, `/system_ex`, remontage R/W | ⚪ Non testés. | ⚪ Aucun montage ou remount exécuté. UID 0 ne prouve pas qu’un remount Orbis réussit. |
| Fichiers | Données d’autres applis, `/user/app`, `/mnt/sandbox/pfsmnt` | Ces chemins étaient absents dans les rapports initiaux. | Leurs répertoires sont visibles dans le rapport PRX; aucun fichier d’une autre appli ni contenu PFS n’a été ouvert. L’accès complet aux jeux/données n’est pas démontré. |
| USB / périphériques | `/dev/ugen*`, `/dev/uhid*`, claviers, récepteurs IR/CEC | ⚪ Inventaire des nœuds pas encore fait. | ⚪ La sonde 01.04 inventorie les noms `ugen*`/`uhid*`; elle ne les ouvre pas et n’envoie aucune commande. Résultat à collecter. |
| Lecteur optique / disques | `/dev/cd0`, DVD/BD, ISO, libdvdread/libdvdcss | Le nœud était absent dans le rapport initial; 01.02 ne pouvait pas l’ouvrir. | Le rapport historique PRX réussit `stat/open(O_RDONLY)`. ⚪ La sonde 01.04 tente en plus `pread` d’un bloc de 2048 octets; résultat à collecter. Cela ne teste toujours pas lecture DVD vidéo, décodage ou menus. |
| Disques internes | `/dev/da0`, `/dev/ada0`, partitions brutes | Nœuds ciblés absents initialement. | `/dev/da0` s’ouvre en lecture seule; `/dev/ada0` reste absent. Aucun octet n’a été lu/écrit et aucune partition n’a été modifiée. |
| Température | `sceKernelGetCpuTemperature`, `sceKernelGetSocSensorTemperature` | ⚪ Symboles introuvables. | ⚪ Symboles introuvables également; aucune fonction n’a été appelée via ces symboles. Les IOCTL `/dev/sbi` donnent les mesures décrites ci-dessous. |
| Température | IOCTL `/dev/sbi` | `/dev/sbi` absent; aucun IOCTL exécuté. | ✅ CPU IOCTL `0x4004A501` retourne 63 °C; SoC `0xC008A502` retourne 55–63 °C pour les IDs 0–15. La structure à deux entiers fonctionne sur ce firmware dans ce test. |
| Fichiers | `lstat()`, `fstat()` | Les appels de base ne sont pas encore isolés dans l’ancien rapport. | ⚪ Ajoutés dans la sonde 01.04; résultat console à collecter. |
| Ventilateur, ICC, LED, buzzer, alimentation | `/dev/icc_fan`, `/dev/icc`, ioctl, veille/extinction | Non testés. | `/dev/icc_fan` s’ouvre en lecture seule; `/dev/icc` reste absent. Aucun ioctl ni commande n’a été envoyé. Contrôle du ventilateur, LED, buzzer et alimentation non démontré. |
| Bluetooth | `/dev/bt`, `/dev/wlanbt`, `libSceBluetoothHid` | ⚪ Aucun test précédent. | ⚪ La sonde 01.04 vérifie les nœuds et tente de charger le module/résoudre trois symboles; aucun appel Bluetooth, scan ou appairage n’est lancé. Résultat à collecter. |
| Réseau | TCP port 80 | Bind refusé avec `EACCES`. | ✅ Bind réussi puis socket fermé. |
| Réseau | mDNS et réutilisation UDP/5353 | Bind mDNS 01.02 refusé `EACCES`. | Le bind 01.02 retourne `EADDRINUSE`; ⚪ 01.04 ajoute `SO_REUSEPORT` et attend passivement si le bind/join aboutit. Résultat à collecter. |
| Réseau | mDNS 5353, SSDP/UPnP 1900, multicast, `getifaddrs` | `getifaddrs` retourne `ENOTSUP`; bind mDNS refusé `EACCES`; bind SSDP et joins retournent 0. | `getifaddrs` retourne aussi `ENOTSUP`; bind mDNS `EADDRINUSE` (service déjà attaché), bind SSDP et joins retournent 0. Aucun paquet n’est envoyé/reçu; découverte réelle non testée. |
| Réseau | `SOCK_RAW`, ping ICMP, Wake-on-LAN, DNS externe | Création du socket raw ICMP réussie; aucun paquet envoyé. Ping, WoL et DNS non testés. | Création du socket raw ICMP réussie; aucun paquet envoyé. Ping, WoL et DNS non testés. |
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

## Source et suivi

- [Plugin Loader GoldHEN : configuration `[default]` et sections Title ID](https://github.com/GoldHEN/GoldHEN_Plugins_Repository)
- [OpenOrbis create-fself : sorties eboot et PRX](https://github.com/OpenOrbis/create-fself)
- [IOCTL PS4 : références communautaires pour `/dev/sbi`](https://www.psdevwiki.com/ps4/IOCTL)
- [Périphériques Orbis : noms connus, notamment `bt` et `wlanbt`](https://www.psdevwiki.com/ps4/Devices)
- [OpenOrbis : identifiant du sysmodule Bluetooth HID](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/blob/master/include/orbis/_types/sysmodule.h)
- [FreeBSD `stat(2)`: différence entre `stat`, `lstat` et `fstat`](https://man.freebsd.org/cgi/man.cgi?apropos=0&manpath=FreeBSD+12.0-RELEASE+and+Ports&query=fstat&sektion=2)
- [Kodi : extensions binaires](https://github.com/xbmc/xbmc/blob/master/docs/README.Linux.md)
- [Kodi : types d’extensions](https://kodi.wiki/view/About_Add-ons)
- [FreeBSD Handbook : ports réservés (comportement FreeBSD générique, pas preuve Orbis)](https://docs.freebsd.org/en/books/handbook/network-servers/)

Les sources communautaires et documents génériques ne remplacent pas une mesure sur la PS4. Les fonctions marquées « non testé » restent ouvertes jusqu’à l’ajout d’une sonde ciblée et d’un résultat console.
