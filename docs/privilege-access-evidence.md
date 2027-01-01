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

### Résultats réels des sondes 01.04

Les rapports ont été récupérés depuis `/data` après lancement des deux PKG :

- [GHPR00001 sans PRX](evidence/2027-01-01-privileges-off-v104.log)
- [GHPR00002 avec PRX](evidence/2027-01-01-privileges-on-v104.log)

| Vérification | GHPR00001 sans PRX | GHPR00002 avec PRX |
|---|---|---|
| UID/EUID/GID/EGID | `1/1/1/1` | `0/0/0/0` |
| `lstat()` | `EPERM` sur tous les chemins demandés, y compris `/app0`, `/data` et `/dev` | `0` sur les chemins visibles; `ENOENT` sur `/app0` et `/savedata0` dans cet espace de noms |
| `fstat()` | Réussit sur le descripteur ouvert de `/dev/bt` | Réussit sur les périphériques ouverts, le témoin USB et `app.db` |
| USB | `/mnt/usb0` absent; pas de témoin ni de nœud `ugen*`/`uhid*` listé | `/mnt/usb0` visible, témoin lu (63 octets), nœud `/dev/ugen0.2` listé, aucun `uhid*` |
| Bluetooth | `/dev/bt` s’ouvre et `fstat` réussit; `/dev/wlanbt` absent | `/dev/bt` et `/dev/wlanbt` s’ouvrent; `fstat` réussit |
| Module Bluetooth | `dlopen` échoue : `Dynamic loading not supported` | Même résultat; ce test ne dit pas si un import statique fonctionne |
| `app.db` | Chemin absent (`ENOENT`) | Ouverture et lecture d’un octet réussies; contenu non journalisé |
| Lecteur optique | `/dev/cd0` absent | Ouverture et `pread` de 2048 octets à l’offset 0 réussis; contenu non journalisé |
| TCP/80 | `EACCES` | bind réussi |
| mDNS UDP/5353 | `SO_REUSEADDR` et `SO_REUSEPORT` acceptés; bind avec les deux options toujours refusé `EACCES` | bind simple `EADDRINUSE`; avec les deux options, bind et join réussissent; aucun datagramme reçu pendant 250 ms |
| SSDP UDP/1900 | bind et join multicast réussis | bind et join multicast réussis |
| Socket raw ICMP | Création réussie | Création réussie |
| `getifaddrs()` | `ENOTSUP` | `ENOTSUP` |
| Température | `/dev/sbi` absent | CPU `63 °C`; IOCTL SoC réussi pour IDs 0–15, valeurs `54–62 °C` |
| Transition RW→RX | Réussie; aucun code exécuté | Réussie; aucun code exécuté |

**Ce qui est démontré :** l’élévation change l’espace de noms visible, l’accès à l’USB, à `/dev/sbi`, au port TCP 80, à `app.db` et à la lecture brute d’un bloc optique. `lstat()` échoue avec `EPERM` dans le témoin et passe sur les chemins visibles avec PRX; `fstat()` fonctionne dans les deux modes quand un descripteur a pu être ouvert. Le nœud `/dev/bt` est ouvrable même sans PRX.

**Limites observées :** la présence/ouverture de `/dev/bt` ne prouve pas l’appairage Bluetooth. `dlopen` n’est pas pris en charge par ce runtime; les imports statiques restent à examiner. La lecture de 2048 octets prouve l’accès brut à `/dev/cd0`, pas la lecture d’un film DVD/Blu-ray ni son décodage. Pour mDNS, `SO_REUSEPORT` permet le bind et le join avec PRX, mais aucun datagramme n’est arrivé pendant la fenêtre courte; la découverte doit être testée avec une requête DNS-SD. SSDP a seulement été lié/rejoint, sans M-SEARCH. `getifaddrs()` reste indisponible dans les deux modes; sockets raw ICMP et RW→RX réussissent déjà sans PRX.

Les lignes de chemin de ces journaux ont un défaut de présentation : le séparateur entre `lstat()` et `stat()` manque, ce qui colle parfois le nombre errno au champ suivant. Les appels ont bien été exécutés et leurs retours sont identifiables, mais la sortie n’est pas propre; la sonde suivante corrigera ce format avant d’ajouter de nouveaux résultats.

### Paquets 01.04

| PKG sur la console | SHA-256 |
|---|---|
| `GHPR00001-privileges-off-01.04.pkg` | `ada04a7ead8be7cb998e19ff1a972225f95a96c8d5b0a49cff3dfb8a9bb1dfcd` |
| `GHPR00002-privileges-on-01.04.pkg` | `4b1a1db6a7c176183e9d79ec663c9884668d2713bca715027098a2c4c215fdaf` |

Les deux passent `pkg_validate`; seules ces deux versions de sondes restent dans `/data/pkg`.

### Résultats réels des sondes 01.05

Les rapports ont été récupérés par FTP depuis `/data` après le lancement des deux PKG :

- [GHPR00001 sans PRX](evidence/2027-01-01-privileges-off-v105.log)
- [GHPR00002 avec PRX](evidence/2027-01-01-privileges-on-v105.log)

| Vérification | GHPR00001 sans PRX | GHPR00002 avec PRX |
|---|---|---|
| UID/EUID/GID/EGID | `1/1/1/1` | `0/0/0/0` |
| NetCtl init | `rc=0` | `rc=0` |
| NetCtl appareil, lien, IP, route, DNS | Les six `GetInfo` retournent `rc=0`; valeurs non journalisées | Les six `GetInfo` retournent `rc=0`; valeurs non journalisées |
| mDNS : bind UDP/5353 | `EACCES`; bind de secours sur port éphémère réussi | Bind UDP/5353 réussi |
| mDNS : join/send | Join réussi; requête DNS-SD de 46 octets envoyée | Join réussi; requête DNS-SD de 46 octets envoyée |
| Datagrams observés sur socket mDNS | `1` | `2` |
| SSDP : bind/join/send | Bind et join réussis; M-SEARCH de 94 octets envoyé | Bind et join réussis; M-SEARCH de 94 octets envoyé |
| Datagrams observés sur socket SSDP | `1` | `19` |
| Lecteur optique | `/dev/cd0` absent (`ENOENT`) | Lecture de 2048 octets aux secteurs 16 et 256; aucune signature ISO9660; tag UDF `2` au secteur 256 |
| `fstatat()` | `errno=78` pour les trois chemins | `errno=78` pour les trois chemins |
| État brut du sysmodule Bluetooth HID | `-2141581311` (`0x805A1001`) | `-2141581311` (`0x805A1001`) |

**Interprétation :** NetCtl est appelable dans les deux modes pour les champs testés; le succès de `GetInfo` ne dit pas si les valeurs IP/DNS sont configurées puisque la sonde ne les affiche pas. Le privilège change bien le bind direct sur UDP/5353. Les requêtes mDNS et SSDP partent dans les deux modes.

La sonde compte les datagrammes reçus sans analyser leur contenu. Le champ `replies` des journaux doit donc être lu comme un nombre de datagrammes, pas comme un nombre de réponses valides : il peut inclure la copie locale de la requête multicast. Les nombres `1`, `2` et `19` ne prouvent pas à eux seuls la découverte d’appareils. La prochaine version devra vérifier le bit QR des paquets DNS et la ligne de statut HTTP des messages SSDP avant de compter une réponse.

La lecture au secteur UDF 256 a renvoyé un tag ID 2, cohérent avec un descripteur Anchor Volume Descriptor Pointer, mais la sonde ne valide ni le CRC/tag checksum ni les descripteurs de volume suivants. On peut conclure à l’accès brut à ces secteurs et à la présence d’un marqueur plausible, pas à une lecture DVD complète. `fstatat()` renvoie le même errno 78 sur tous les chemins dans les deux modes; le résultat ne montre aucune différence d’élévation et reste à vérifier comme API non prise en charge par ce runtime. Le résultat Bluetooth est gardé brut et non interprété; il est identique dans les deux modes et ne prouve ni l’état fonctionnel du Bluetooth ni un accès HID.

### Paquets 01.05

| PKG prêt à tester | Title ID | Mode | SHA-256 | Validation |
|---|---|---|---|---|
| `GHPR00001-privileges-off-01.05.pkg` | `GHPR00001` | sans PRX | `052832cff386fd5c2f10ee1315e9e6e273610a3017e4adee99cc01978ed3b368` | `pkg_validate` réussi; transféré dans `/data/pkg`; SHA relu par FTP identique |
| `GHPR00002-privileges-on-01.05.pkg` | `GHPR00002` | PRX par Title ID | `a59fae433e258a9c9a461df783d6953db098017c7ef553634c4fd908beec89d9` | `pkg_validate` réussi; transféré dans `/data/pkg`; SHA relu par FTP identique |

Les fichiers sont dans `bin/goldhen-probes-v105/` et sur la console dans `/data/pkg/`; les deux fichiers ont été relus par FTP et leurs SHA-256 correspondent aux PKG locaux. La sonde 01.05 garde UID et Title ID comme contrôle, puis teste NetCtl (retours seulement), envoie une requête DNS-SD mDNS et un SSDP M-SEARCH, compte les datagrammes sans enregistrer le contenu, lit les signatures des secteurs optiques 16 et 256, appelle `fstatat()` sur trois chemins et demande l’état brut du sysmodule Bluetooth. Elle n’essaie pas de charger un module Bluetooth, de s’appairer, d’écrire sur le disque ou de modifier l’état système.

**État console :** les paquets ont été lancés; les rapports sont archivés ci-dessus. L’ancien 01.04 a été supprimé de `/data/pkg`; Kodi/VLC et les deux nouveaux PKG 01.05 sont restés présents.

## Inventaire demandé : capacités et niveau de preuve

Légende : **✅ observé** sur la PS4 dans le contexte indiqué; **⚪ non testé**; **🟠 affirmation trop générale ou non étayée**.

| Catégorie | Fonction ou ressource | État sandbox / sans PRX | État avec le PRX et limites |
|---|---|---|---|
| Fichiers | USB monté sous `/mnt/usb0` | Le chemin était absent dans le rapport initial. | ✅ Visible avec PRX dans GHPR00002; le fichier témoin a été lu (63 octets). Cela ne démontre pas l’écriture libre sur toute la clé. |
| Fichiers | `/user`, `/user/app`, `/system_data`, `app.db` | Absents dans les rapports initiaux. | ✅ Les répertoires sont visibles par stat/readdir; une lecture d’un octet d’`app.db` réussit. Le contenu n’est pas journalisé et aucune écriture n’a été faite. |
| Fichiers | `/user/data/kodi`, espace persistant, limite de taille | ⚪ Pas essayé. La sonde ne démontre ni ce chemin précis, ni une capacité illimitée. | ⚪ Le chemin Kodi, les quotas, les droits d’écriture et la persistance restent à mesurer. |
| Fichiers | `/system`, `/system_ex`, remontage R/W | ⚪ Non testés. | ⚪ Aucun montage ou remount exécuté. UID 0 ne prouve pas qu’un remount Orbis réussit. |
| Fichiers | Données d’autres applis, `/user/app`, `/mnt/sandbox/pfsmnt` | Ces chemins étaient absents dans les rapports initiaux. | Leurs répertoires sont visibles dans le rapport PRX; aucun fichier d’une autre appli ni contenu PFS n’a été ouvert. L’accès complet aux jeux/données n’est pas démontré. |
| USB / périphériques | `/dev/ugen*`, `/dev/uhid*`, claviers, récepteurs IR/CEC | `/dev/bt` ouvrable; aucun `ugen*`/`uhid*` listé dans le namespace du test. | `/dev/ugen0.2` listé; aucun `uhid*`. Aucun nœud USB brut ouvert ni commande envoyée. Claviers, IR et CEC non testés. |
| Lecteur optique / disques | `/dev/cd0`, DVD/BD, ISO, libdvdread/libdvdcss | `/dev/cd0` absent. | ✅ Ouverture et lecture brute de 2048 octets à l’offset 0. Le contenu n’est pas journalisé. Lecture d’un film, navigation DVD, protections et décodage non testés. |
| Disques internes | `/dev/da0`, `/dev/ada0`, partitions brutes | Nœuds ciblés absents initialement. | `/dev/da0` s’ouvre en lecture seule; `/dev/ada0` reste absent. Aucun octet n’a été lu/écrit et aucune partition n’a été modifiée. |
| Température | `sceKernelGetCpuTemperature`, `sceKernelGetSocSensorTemperature` | ⚪ Symboles introuvables. | ⚪ Symboles introuvables également; aucune fonction n’a été appelée via ces symboles. Les IOCTL `/dev/sbi` donnent les mesures décrites ci-dessous. |
| Température | IOCTL `/dev/sbi` | `/dev/sbi` absent; aucun IOCTL exécuté. | ✅ CPU IOCTL `0x4004A501` retourne 63 °C; SoC `0xC008A502` retourne 54–62 °C dans 01.04 (55–63 °C dans 01.02) pour les IDs 0–15. La structure à deux entiers fonctionne sur ce firmware dans ces tests. |
| Fichiers | `lstat()`, `fstat()` | `lstat()` renvoie `EPERM` même pour `/app0`; `fstat()` réussit sur `/dev/bt` ouvert. | `lstat()` réussit sur les chemins présents; `fstat()` réussit sur les descripteurs ouverts. Journal 01.04 présente un défaut de saut de ligne, sans perte des codes errno. |
| Ventilateur, ICC, LED, buzzer, alimentation | `/dev/icc_fan`, `/dev/icc`, ioctl, veille/extinction | Non testés. | `/dev/icc_fan` s’ouvre en lecture seule; `/dev/icc` reste absent. Aucun ioctl ni commande n’a été envoyé. Contrôle du ventilateur, LED, buzzer et alimentation non démontré. |
| Bluetooth | `/dev/bt`, `/dev/wlanbt`, `libSceBluetoothHid` | `/dev/bt` s’ouvre; `/dev/wlanbt` absent. | `/dev/bt` et `/dev/wlanbt` s’ouvrent. `dlopen` répond `Dynamic loading not supported` dans les deux modes; scan et appairage non testés. |
| Réseau | TCP port 80 | Bind refusé avec `EACCES`. | ✅ Bind réussi puis socket fermé. |
| Réseau | mDNS et réutilisation UDP/5353 | Même avec `SO_REUSEADDR`/`SO_REUSEPORT`, bind refusé `EACCES`. | `SO_REUSEPORT` rend le bind/join possible malgré un bind simple `EADDRINUSE`; aucune réception sous 250 ms. DNS-SD réel à tester. |
| Réseau | mDNS 5353, SSDP/UPnP 1900, multicast, `getifaddrs` | `getifaddrs` retourne `ENOTSUP`; mDNS refuse bind `EACCES` même avec options de réutilisation; SSDP bind/join réussissent. | `getifaddrs` retourne aussi `ENOTSUP`; mDNS partage le port avec `SO_REUSEPORT`, mais aucun datagramme n’arrive sur 250 ms. SSDP bind/join réussissent. Aucun M-SEARCH/DNS-SD n’a encore été envoyé. |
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

### Utilisation pratique des capacités observées

Les exemples ci-dessous décrivent les opérations déjà mesurées. Ils indiquent ce qu’un port Kodi/VLC peut tenter, sans étendre les résultats au-delà de la PS4 et du firmware testés.

| Besoin | Opération de départ | Ce que le résultat permet de conclure |
|---|---|---|
| Parcourir une clé USB | Énumérer `/mnt/usb0`, `/mnt/usb1`, etc. avec `opendir/readdir`, puis ouvrir les médias avec `open(O_RDONLY)` et lire normalement. Traiter `ENOENT`, `EACCES` et le retrait du volume. | Avec PRX, `/mnt/usb0` et le fichier témoin sont visibles et lisibles. Détection à chaud, écriture, tous les formats de volume et les autres ports ne sont pas qualifiés. |
| Lire la température | Ouvrir `/dev/sbi` en lecture seule puis appeler `ioctl(fd, 0x4004A501, &int_celsius)`; pour SoC, passer une paire d’entiers `{sensor_id, temperature}` à `0xC008A502`, IDs 0–15. Vérifier le retour ioctl avant d’utiliser la valeur. | Les deux IOCTL ont rendu des températures avec le PRX; `/dev/sbi` est absent sans PRX. Les symboles `sceKernelGet*Temperature` n’ont pas été résolus et ne sont donc pas la méthode validée ici. |
| Écouter sur TCP/80 | Créer un socket TCP IPv4, faire `bind()` sur le port 80 et traiter le code retour/`errno`; fermer le socket après ce test. | Le bind a réussi avec PRX et échoué `EACCES` sans PRX. Le port peut déjà être occupé (`EADDRINUSE`); ce résultat ne valide pas à lui seul un serveur HTTP complet. |
| Recevoir mDNS | Créer un socket UDP, activer `SO_REUSEADDR` et `SO_REUSEPORT`, binder UDP/5353, rejoindre `224.0.0.251`, puis envoyer/recevoir et parser DNS-SD. | Le bind/join a réussi avec PRX, mais la sonde passive n’a reçu aucun datagramme en 250 ms. Cela ne valide pas encore la découverte; la prochaine sonde doit émettre une requête DNS-SD et compter les réponses. |
| Lire un disque optique | Ouvrir `/dev/cd0` en lecture seule, lire des blocs de 2048 octets et vérifier les signatures de volume aux secteurs concernés. | Une lecture de bloc a réussi avec PRX. Le support présent, la table de fichiers, les DVD vidéo, menus, chiffrement et décodage ne sont pas validés. |
| Utiliser Bluetooth | À ce stade, seulement vérifier l’existence et l’ouverture de `/dev/bt` et `/dev/wlanbt`; utiliser les API `sceBluetooth*` uniquement après validation d’un import déclaré et de son ABI. | `/dev/bt` s’ouvre dans les deux modes; `/dev/wlanbt` seulement avec PRX. Aucun scan, appairage, HID ou chargement dynamique de module n’est validé. |
| Lire un fichier système | Ouvrir explicitement en `O_RDONLY`, lire le minimum nécessaire et ne jamais confondre visibilité avec permission d’écriture. | Un octet de `app.db` a été lu avec PRX; cela ne qualifie ni la structure SQLite, ni les autorisations sur les autres bases. |
| Accéder à un descripteur déjà ouvert | Employer `fstat(fd, ...)` après un `open()` réussi; utiliser `lstat(path, ...)` si l’on veut examiner le lien lui-même sans le suivre. Toujours journaliser retour et errno. | `fstat` réussit sur les descripteurs ouverts dans les deux modes. `lstat` a rendu `EPERM` dans le namespace du témoin et a fonctionné sur les chemins visibles avec PRX. |

Pour Kodi/VLC, ces résultats sont des primitives système : le code d’intégration doit encore gérer l’énumération des volumes, les formats média, le cycle de vie des sockets, le retrait de périphérique et les erreurs. Aucun privilège testé ne remplace un backend de lecture, un pilote ou une API Orbis adaptée.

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
| Bluetooth | `/dev/bt`, `libSceBluetoothHid`, appairage et périphériques tiers | `/dev/bt` est ouvrable; aucune API HID appelée. | `/dev/bt` et `/dev/wlanbt` sont ouvrables; `dlopen` échoue car le runtime n’a pas le chargement dynamique. La présence du sysmodule, l’import statique, l’énumération de périphériques et l’appairage restent à mesurer. |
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

## Prochaines sondes proposées

Après les résultats 01.05 ci-dessus, la sonde suivante devra qualifier les réponses réseau. La 01.05 couvre déjà les premiers points :

1. **Découverte réseau réelle** : une requête DNS-SD mDNS et un `M-SEARCH` SSDP sont envoyés; le nombre de datagrammes est journalisé, sans analyse de leur contenu. Une prochaine sonde doit reconnaître les réponses protocolaires avant de les compter.
2. **API réseau Orbis** : NetCtl est interrogé pour appareil, lien, IP, route et DNS; seules les valeurs de retour sont enregistrées.
3. **Média optique** : les secteurs 16 et 256 sont lus en lecture seule pour rechercher les marqueurs ISO9660/UDF.
4. **Bluetooth** : l’état brut du sysmodule est demandé par l’API du Kit; aucun pairing, HID ou chargement dynamique n’est lancé.

Ensuite, la prochaine sonde pourra examiner la persistance dans un emplacement appartenant à l’application; `fstatat()` renvoie actuellement errno 78 dans les deux modes et ne mérite pas d’être répété sans changement de runtime. Les tests déjà concluants (USB, `/dev/sbi`, TCP/80, `lstat/fstat`) ont été retirés; UID/Title ID restent comme contrôle d’identité. Le défaut de présentation des lignes `lstat/stat` de 01.04 n’existe pas dans cette sonde.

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
