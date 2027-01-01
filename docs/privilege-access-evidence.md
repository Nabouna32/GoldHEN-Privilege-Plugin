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

Le contraste UID, chemins, témoin USB, `/dev/sbi`, lectures de température et bind TCP/80 confirme l’effet du PRX pour ces opérations testées. La sonde ne prouve pas l’accès universel à tous les sous-systèmes. Le bind mDNS `EADDRINUSE` avec PRX est ambigu car un service occupe déjà le port; l’adhésion multicast renvoyant 0 ne prouve pas à elle seule une découverte fonctionnelle. La sonde n’a envoyé aucun paquet et n’a exécuté aucun code généré. Les seules différences retenues dans cette table sont celles qui distinguent effectivement OFF et ON.

### Résultats réels des sondes 01.04

Les rapports ont été récupérés depuis `/data` après lancement des deux PKG :

- [GHPR00001 sans PRX](evidence/2027-01-01-privileges-off-v104.log)
- [GHPR00002 avec PRX](evidence/2027-01-01-privileges-on-v104.log)

| Vérification | GHPR00001 sans PRX | GHPR00002 avec PRX |
|---|---|---|
| UID/EUID/GID/EGID | `1/1/1/1` | `0/0/0/0` |
| `lstat()` | `EPERM` sur tous les chemins demandés, y compris `/app0`, `/data` et `/dev` | `0` sur les chemins visibles; `ENOENT` sur `/app0` et `/savedata0` dans cet espace de noms |
| USB | `/mnt/usb0` absent; pas de témoin ni de nœud `ugen*`/`uhid*` listé | `/mnt/usb0` visible, témoin lu (63 octets), nœud `/dev/ugen0.2` listé, aucun `uhid*` |
| Bluetooth | `/dev/wlanbt` | Absent | Visible/ouvert avec PRX; aucune fonction HID validée |
| `app.db` | Chemin absent (`ENOENT`) | Ouverture et lecture d’un octet réussies; contenu non journalisé |
| Lecteur optique | `/dev/cd0` absent | Ouverture et `pread` de 2048 octets à l’offset 0 réussis; contenu non journalisé |
| TCP/80 | `EACCES` | bind réussi |
| mDNS UDP/5353 | `SO_REUSEADDR` et `SO_REUSEPORT` acceptés; bind avec les deux options toujours refusé `EACCES` | bind simple `EADDRINUSE`; avec les deux options, bind et join réussissent; aucun datagramme reçu pendant 250 ms |
| Température | `/dev/sbi` absent | CPU `63 °C`; IOCTL SoC réussi pour IDs 0–15, valeurs `54–62 °C` |

**Ce qui est démontré :** l’élévation change l’espace de noms visible, l’accès à l’USB, à `/dev/sbi`, au port TCP 80, à `app.db` et à la lecture brute d’un bloc optique. `lstat()` échoue avec `EPERM` dans le témoin et passe sur les chemins visibles avec PRX. Le nœud `/dev/wlanbt` apparaît avec PRX; aucune fonction Bluetooth de haut niveau n’est validée.

**Limites observées :** la présence/ouverture de `/dev/bt` ne prouve pas l’appairage Bluetooth. `dlopen` n’est pas pris en charge par ce runtime; les imports statiques restent à examiner. La lecture de 2048 octets prouve l’accès brut à `/dev/cd0`, pas la lecture d’un film DVD/Blu-ray ni son décodage. Le compteur de datagrammes 01.05 ne distinguait pas une réponse d’une copie locale de requête; aucune conclusion de découverte n’en est tirée. La sonde 01.06 analyse QR DNS et le statut HTTP 200 SSDP.

Les rapports 01.04 gardent un défaut de présentation dans les lignes `lstat/stat` : le séparateur manque et colle parfois l’errno au champ suivant. C’est une limite historique de ces deux fichiers; les sondes 01.05/01.06 n’incluent plus cette sortie.

### Paquets 01.04

| PKG sur la console | SHA-256 |
|---|---|
| `GHPR00001-privileges-off-01.04.pkg` | `ada04a7ead8be7cb998e19ff1a972225f95a96c8d5b0a49cff3dfb8a9bb1dfcd` |
| `GHPR00002-privileges-on-01.04.pkg` | `4b1a1db6a7c176183e9d79ec663c9884668d2713bca715027098a2c4c215fdaf` |

Les deux ont passé `pkg_validate` et ont été transférés; ils ont ensuite été supprimés de `/data/pkg/` avant l’envoi des 01.05.

### Résultats utiles 01.05 : différences confirmées

- [Rapport OFF](evidence/2027-01-01-privileges-off-v105.log)
- [Rapport ON](evidence/2027-01-01-privileges-on-v105.log)

| Accès qui change | Sandbox, GHPR00001 | Avec PRX, GHPR00002 | Méthode utile |
|---|---|---|---|
| Bind UDP/5353 pour mDNS | `bind()` sur `0.0.0.0:5353` renvoie `EACCES`; un bind éphémère réussit | Bind direct sur UDP/5353 réussit | Socket `AF_INET/SOCK_DGRAM`; activer `SO_REUSEADDR` et `SO_REUSEPORT`; `bind`; rejoindre `224.0.0.251` avec `IP_ADD_MEMBERSHIP`. Sans privilège, le fallback éphémère peut envoyer une requête, mais ne permet pas de réserver le port 5353. |
| Lecteur optique brut | `/dev/cd0` absent (`ENOENT`) | Lecture de 2048 octets aux secteurs 16 et 256; tag UDF 2 au secteur 256 | `open("/dev/cd0", O_RDONLY)` puis `pread(fd, buffer, 2048, secteur * 2048)`. Ce résultat ne prouve pas encore une lecture DVD complète. |

Le compteur 01.05 ne distinguait pas les réponses des copies locales des requêtes multicast. Ses nombres ne sont donc pas retenus comme preuve de découverte.

### Paquets 01.05 (historique)

Les deux PKG 01.05 ont été validés, transférés puis lancés. Ils ont depuis été supprimés de `/data/pkg/` au profit de 01.06. Leurs rapports restent archivés ci-dessus.

### Paquets 01.06 prêts sur la console

| PKG | Title ID | Mode | SHA-256 | État |
|---|---|---|---|---|
| `GHPR00001-privileges-off-01.06.pkg` | `GHPR00001` | sans PRX | `f497ccf0557ed31d849f58e8fa4124ad13862e5a82f6c1e2ff49f9605f40c3ee` | `pkg_validate` réussi; envoyé et SHA relu via FTP |
| `GHPR00002-privileges-on-01.06.pkg` | `GHPR00002` | PRX par Title ID | `dc3b3cf2641aa1d4544d0a4de543646546935f0adfc21940069c52203667422e` | `pkg_validate` réussi; envoyé et SHA relu via FTP |

01.06 remplace les vérifications déjà communes par trois essais ciblés : réponses protocolaires mDNS/SSDP (QR DNS ou statut HTTP 200), chaîne UDF à partir de l’ancre du secteur 256 avec contrôle checksum/CRC, et nombre d’entrées de `/user/app` sans enregistrer les Title IDs. Les rapports ont été récupérés depuis `/data` après lancement des deux sondes :

- [Rapport OFF 01.06](evidence/2027-01-01-privileges-off-v106.log)
- [Rapport ON 01.06](evidence/2027-01-01-privileges-on-v106.log)

| Vérification | GHPR00001 sans PRX | GHPR00002 avec PRX | Conclusion |
|---|---|---|---|
| UID/EUID/GID/EGID | `1/1/1/1` | `0/0/0/0` | Le PRX élève bien l’identité du processus ciblé. |
| Réponse mDNS (DNS QR) | 1 réponse valide; bind 5353 refusé `EACCES`, fallback éphémère réussi | 1 réponse valide; bind 5353 réussi | Les deux modes ont reçu une réponse; le gain mesuré reste la réservation directe du port 5353 avec PRX. Un seul essai, sans source ni contenu enregistrés. |
| Réponse SSDP (`HTTP/1.x 200`) | 18 réponses valides | 20 réponses valides | Les deux modes communiquent avec des répondants SSDP. Ces compteurs uniques, pris à des instants distincts, ne prouvent pas un avantage du PRX. |
| Lecteur optique / UDF | `/dev/cd0` absent (`ENOENT`) | Lecture 2048 octets; ISO9660 absent; ancre UDF tag 2, checksum et CRC valides; VDS à LBA 32, 32 Kio lus : 1 PVD, 1 partition, 1 LVD, 1 terminateur, aucune erreur | L’accès brut et la lecture de la chaîne UDF sont confirmés uniquement avec PRX; lecture d’un film non testée. |
| `/user/app` | `opendir` échoue `ENOENT` | `opendir` réussit; 41 entrées; noms non journalisés | L’énumération du répertoire est confirmée uniquement avec PRX; cela ne prouve pas l’accès au contenu de chaque application. |

Le résultat mDNS est compatible avec une réponse réelle puisque le parseur ne compte que les datagrammes ayant le bit DNS QR à 1. Comme ni l’adresse source ni le contenu n’ont été conservés, on ne l’utilise pas pour identifier un service. SSDP est confirmé dans les deux modes; l’écart de compte 18/20 n’est pas traité comme une différence de privilège. La sonde n’a pas modifié de fichier ni écrit de données sur le disque optique.

## Catalogue complet des pistes à vérifier

Ce catalogue reprend les fonctions mentionnées dans le texte fourni. Les affirmations externes restent des hypothèses tant qu’un appel reproductible n’a pas été mesuré sur cette PS4. Une fonction identique en OFF et ON ne sera pas ajoutée à la matrice des privilèges; on ne garde que les tests incomplets qui pourraient encore révéler une différence utile.

Légende : **🟢 écart confirmé**, **🟡 accès partiellement mesuré**, **⚪ à tester**, **🔒 action mutatrice non lancée**.

| Domaine et piste | Statut | Méthode de vérification / commande à employer |
|---|---|---|
| USB monté (`/mnt/usb0`, `usb1`…), navigation et lecture | 🟢 Lecture `/mnt/usb0` confirmée avec PRX; OFF ne voit pas le montage | `opendir/readdir`, puis `open(path, O_RDONLY)` et `read`. Les noms des médias ne vont pas dans le klog. |
| Écriture USB, retrait à chaud et autres volumes | ⚪ Lecture seule validée; écriture non mesurée | Si nécessaire, canari unique avec `open(O_CREAT|O_EXCL|O_WRONLY)`, write/read, puis unlink; aucun fichier existant écrasé. Tester le retrait seulement avec une clé de test. |
| `/user/app`, `/user/data`, `/system_data`, DB système (`app.db`) | 🟡 Accès à `/system_data/priv/mms/app.db` confirmé en lecture d’un octet; inventaire d’apps à qualifier | 01.06 fait `opendir/readdir` de `/user/app` et journalise uniquement le nombre d’entrées. Pour les DB : `open(O_RDONLY)` et lecture minimale, contenu non journalisé. Écriture DB non prévue. |
| `/system`, `/system_ex`, remontage R/W | ⚪ Visibilité ciblée déjà relevée; remount non testé | `stat/access/open(O_RDONLY)` sur chemins précis; ne pas appeler `mount`/`nmount` en R/W sur la console. |
| PFS, `/mnt/sandbox/pfsmnt`, UFS/exFAT/ISO et montages noyau | ⚪ Hypothèses à vérifier | `stat` et inventaire en lecture seule (`statfs` si l’ABI Kit est disponible). Ne pas monter ni modifier une image pendant une sonde de privilèges. |
| Lecteur DVD/Blu-ray (`/dev/cd0`), ISO9660/UDF, libdvdread/libdvdcss | 🟢 Accès brut différentiel; lecture de film pas validée | `open("/dev/cd0", O_RDONLY)` puis `pread(..., 2048, LBA*2048)`. 01.06 contrôle l’ancre UDF au LBA 256, tag checksum/CRC et premiers descripteurs VDS; cela ne remplace pas un test de lecture DVD dans Kodi/VLC. |
| Disques bruts (`/dev/da0`, `/dev/ada0`), NOR/NVS/flash | 🟡 Certains nœuds ont été ouverts; aucun contenu ni écriture validés | Inventorier et tenter seulement `open(O_RDONLY)` sur un chemin précis; lire au plus les blocs nécessaires à l’identification. **Aucune écriture** sur partitions, NVS, NOR ou flash. |
| Températures CPU/SoC | 🟢 Température lue avec PRX via `/dev/sbi` | `open("/dev/sbi", O_RDONLY)`; `ioctl(fd, 0x4004A501, &cpu)`; SoC : `ioctl(fd, 0xC008A502, &{sensor_id, temperature})`, IDs testés 0–15. Les fonctions `sceKernelGetCpuTemperature` et `sceKernelGetSocSensorTemperature` restent à vérifier par import direct : la recherche de symbole seule ne les appelle pas. |
| Ventilateur (`/dev/icc_fan`, ioctl `0xC01C8F07`) | 🟡 Ouverture en lecture seule relevée; commande non testée | Vérifier seulement l’ouverture et les ioctls de lecture dont ABI documentée. Ne pas changer le seuil de ventilation. |
| ICC : LED, buzzer, veille, arrêt et alimentation (`/dev/icc`) | 🔒 Non testé | La disponibilité du nœud ne prouve aucune commande. Ne pas déclencher LED/buzzer, veille ou arrêt dans une sonde automatisée. |
| Périphériques USB bas niveau (`/dev/ugen*`, `/dev/uhid*`), claviers/IR/CEC | 🟡 `/dev/ugen0.2` visible avec PRX; contrôle réel non testé | Inventorier les noms sans les journaliser; tester au plus `open(O_RDONLY|O_NONBLOCK)` sur un nœud choisi. Ne pas envoyer de rapports HID ni de commandes CEC. |
| Bluetooth et manettes tierces | ⚪ Accès fonctionnel non établi | Vérifier imports statiques/API déclarées puis une lecture d’état sans pairing. Pas de pairing, émission HID ou changement de contrôleur dans la sonde. |
| Ports TCP privilégiés (<1024) | 🟢 TCP/80 refusé sans PRX, bind réussi avec PRX | `socket(AF_INET, SOCK_STREAM, 0)` puis `bind()` sur le port; journaliser retour et `errno`. Le test ne lance pas un serveur complet. |
| mDNS / DNS-SD UDP 5353 | 🟢 Bind direct 5353 différentiel; réponse QR observée dans les deux modes | `SO_REUSEADDR`, `SO_REUSEPORT`, `bind(0.0.0.0:5353)`, `IP_ADD_MEMBERSHIP(224.0.0.251)`, requête PTR `_services._dns-sd._udp.local`, QR=0x8001; compter seulement les paquets DNS avec QR=1. |
| SSDP / UPnP UDP 1900 | ⚪ Réponses HTTP 200 observées dans les deux modes; aucun gain de privilège établi | 01.06 a reçu 18 réponses OFF et 20 ON. Ne pas traiter cet écart ponctuel comme un gain; ne pas garder SSDP dans la matrice des différences tant qu’un essai répété ne montre pas une permission bloquée en OFF. |
| Sockets raw ICMP, ping et Wake-on-LAN | ⚪ Le socket seul ne valide pas l’échange réseau | Un essai ICMP doit utiliser une cible locale choisie, un paquet et un délai courts; ne pas scanner le réseau. WoL reste séparé, car il réveille effectivement une machine. |
| DNS externe, interfaces, multicast, sockets POSIX/libSceNet | ⚪ Connectivité applicative non établie | Résoudre un nom de test puis ouvrir une connexion TCP courte; ne jamais imprimer IP, MAC, SSID ou DNS. `sceNetCtlGetInfo` ne suffit pas à prouver la résolution ou la connectivité. |
| SMB/NFS en espace utilisateur et montage noyau | ⚪ Non testé dans Kodi/VLC par cette sonde | Séparer client SMB/NFS de `mount/nmount`; tester d’abord une lecture de partage connue dans l’application. Un montage noyau ne sera pas tenté dans cette sonde. |
| Mémoire exécutable/JIT (`mmap`, `mprotect`) | 🟡 Changement RW→RX seul ne prouve pas l’exécution JIT | Test futur isolé : buffer inoffensif dans le processus de la sonde, `mmap(RW)`, `mprotect(RX)`, appel d’une fonction qui retourne une constante, puis unmap. Aucun code injecté dans un autre processus. |
| Résolution de symboles (`dlsym`, `sceKernelDlsym`, `sys_dynlib_dlsym`) | ⚪ À tester séparément du chargement PRX | Résoudre un symbole public connu et appeler uniquement une API sans effet de bord; journaliser adresse présente/absente et code retour, pas d’exploration arbitraire de toutes les bibliothèques. Le patch GoldHEN `sys_dynlib_dlsym` n’est pas validé par les sondes actuelles. |
| Chargement dynamique de PRX (`sceKernelLoadStartModule`) et addons binaires Kodi | ⚪ Piste conservée; aucun chargement d’addon validé | Construire un PRX témoin minimal avec un export inoffensif, produire le format Fake-SELF/PRX selon `create-fself --help`, le placer dans un chemin contrôlé, puis comparer le retour de `sceKernelLoadStartModule` OFF/ON et décharger le module si le retour le permet. Ne pas conclure que `.sprx` téléchargé fonctionne avant ce test. |
| Différence `dlopen` / imports statiques / FSELF | ⚪ À documenter après le témoin minimal | `dlopen` du runtime actuel a échoué avec “Dynamic loading not supported”; cela ne teste pas `sceKernelLoadStartModule`, `sceKernelDlsym` ou le syscall `sys_dynlib_dlsym`. Vérifier ABI, signature, dépendances et emplacement indépendamment. |
| `ptrace`, mémoire d’un autre processus et injection | 🔒 Pas de cible d’application réelle | Si besoin, test futur limité à un enfant créé par la sonde elle-même. Aucun attachement/injection dans un jeu, Kodi, VLC ou ShellUI. |
| `sysctl`, priorités/affinité CPU, lancement d’autres apps | ⚪ Lecture sûre à préciser; réglages non testés | Lire des sysctl non sensibles et retourner les codes. Ne pas modifier le noyau ni l’ordonnanceur; lancement d’une autre app via service Orbis se teste séparément. |
| Notifications, installation PKG, DB de notification, gestion de veille | ⚪ Non testé | API documentée, d’abord appel de lecture/validation; aucune installation silencieuse, écriture DB, extinction ou mise en veille automatisée. |
| Vidéo/audio : `libSceVideodec2`, `libSceAjm`, H.264/HEVC, passthrough | ⚪ Hors sonde de privilèges | Test à faire dans Kodi/VLC avec un fichier connu et lecture de logs du backend : API vidéo, formats/profils, API audio et bitstream. Le syscall/UID ne prouve pas l’accélération. |
| Affichage : GNM/GNMX, Mesa/Vulkan, Piglet/OpenGL ES | ⚪ Hors sonde de privilèges | Valider chaque backend par un test d’écran dans l’application; l’élévation seule ne fournit ni pilote ni couche graphique. |
| Kodi Python, dépôts officiels et addons `.prx` compilés Orbis | ⚪ Non testé de bout en bout | Python pur : téléchargement/installation/exécution dans le profil Kodi. Binaire : dépôt, signature/format, ABI, chargement dynamique et appels réels; ne pas confondre avec le PRX GoldHEN qui charge l’application au démarrage. |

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
| Température | IOCTL `/dev/sbi` | `/dev/sbi` absent; aucun IOCTL exécuté. | ✅ CPU IOCTL `0x4004A501` retourne 63 °C; SoC `0xC008A502` retourne 54–62 °C dans 01.04 (55–63 °C dans 01.02) pour les IDs 0–15. La structure à deux entiers fonctionne sur ce firmware dans ces tests. |
| Fichiers | `lstat()` sur chemins connus | `EPERM` sur les chemins testés. | Réussit sur les chemins visibles avec PRX. |
| Ventilateur, ICC, LED, buzzer, alimentation | `/dev/icc_fan`, `/dev/icc`, ioctl, veille/extinction | Non testés. | `/dev/icc_fan` s’ouvre en lecture seule; `/dev/icc` reste absent. Aucun ioctl ni commande n’a été envoyé. Contrôle du ventilateur, LED, buzzer et alimentation non démontré. |
| Bluetooth | Nœud `/dev/wlanbt` | Absent dans la sonde sans PRX. | Présent/ouvert avec PRX; aucune API HID ni action Bluetooth n’est validée. |
| Réseau | TCP port 80 | Bind refusé avec `EACCES`. | ✅ Bind réussi puis socket fermé. |
| Réseau | SMB/NFS en espace utilisateur et montage noyau | ⚪ Kodi/VLC et les montages ne sont pas testés par cette sonde. | ⚪ L’accès USB ne démontre pas le montage SMB/NFS. Les clients en espace utilisateur et les montages système sont deux sujets distincts. |
| Code | Python Kodi, scripts, Lua | ⚪ Kodi et ses extensions ne sont pas testés ici. Python interprété n’a pas besoin de transformer chaque script en code natif exécutable. | ⚪ Le succès du syscall ne prouve pas le fonctionnement des extensions Python ou Lua. |
| Code | `.sprx` téléchargés et addons binaires Kodi | ⚪ Non testés. | Le PRX GoldHEN de cette expérience est chargé par le Plugin Loader, ce qui ne valide pas le chargeur d’addons Kodi. Compatibilité ABI, dépendances, exports et chemin de chargement restent à établir. |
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
| Réserver mDNS | Créer un socket UDP; activer `SO_REUSEADDR`/`SO_REUSEPORT`; binder 5353; joindre `224.0.0.251`; envoyer la requête PTR `_services._dns-sd._udp.local`. | Le bind direct a échoué `EACCES` sans PRX et réussi avec PRX. La 01.06 ne comptera que les datagrammes avec le bit DNS QR à 1. |
| Lire un disque optique | Ouvrir `/dev/cd0` en lecture seule, lire des blocs de 2048 octets et vérifier les signatures de volume aux secteurs concernés. | Une lecture de bloc a réussi avec PRX. Le support présent, la table de fichiers, les DVD vidéo, menus, chiffrement et décodage ne sont pas validés. |
| Vérifier le Bluetooth étendu | Examiner le nœud `/dev/wlanbt` et les imports statiques déclarés; ne pas lancer de pairing ni d’écriture HID. | La présence du nœud avec PRX ne valide pas encore une fonction Bluetooth utilisable. |
| Lire un fichier système | Ouvrir explicitement en `O_RDONLY`, lire le minimum nécessaire et ne jamais confondre visibilité avec permission d’écriture. | Un octet de `app.db` a été lu avec PRX; cela ne qualifie ni la structure SQLite, ni les autorisations sur les autres bases. |
| Examiner les chemins de fichiers | Utiliser `lstat(path, ...)` et journaliser son retour/errno sur un chemin connu. | `lstat` a renvoyé EPERM sans PRX et réussi sur les chemins visibles avec PRX. Le succès de `fstat` identique dans les deux modes est omis de la comparaison. |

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
| Audio bas niveau | /dev/dsp*, AudioOut, fréquence 48 kHz, passthrough DTS-HD/TrueHD | Aucun test de sortie audio, fréquence, bitstream ou nœud audio. Les canaux de jeu et le comportement de Kodi/VLC sont hors du périmètre de la sonde. |
| Sécurité / SAMU | /dev/sbl_srv, clés, signatures, déchiffrement PFS | Non testé. Aucune commande SAMU, clé ou archive chiffrée n’a été lue ou modifiée. |
| NVS / flash | /dev/nvs, /dev/sflash0, flags boot, UART, région console | Non testé. La sonde n’ouvre pas ces chemins. Aucune écriture de flash/NVS n’est faite; ces affirmations ne doivent pas être présentées comme capacité acquise. |
| Saves et trophées | libSceSaveData, sdimg/PFS, données de tous profils | Non testé. Aucun fichier de sauvegarde ou trophée n’a été consulté. Le résultat ne permet pas de conclure à l’accès à tous les comptes ou jeux. |
| Bluetooth | Nœud `/dev/wlanbt` et fonction HID | Nœud non visible. | Nœud visible; pairing, HID et API utilisable restent à tester. |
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

## Suite prévue après 01.06

1. **Chargement dynamique PRX** : séparer résolution `sceKernelDlsym`/`sys_dynlib_dlsym` et chargement `sceKernelLoadStartModule`. Utiliser un PRX témoin minimal inoffensif, vérifier d’abord `create-fself --help` et l’ABI du Kit, puis comparer les codes retour OFF/ON. Le test `dlopen` qui échoue dans le runtime ne remplace pas ces appels.
2. **Écriture USB réversible** : si ce test apporte une réponse utile, créer avec `O_CREAT|O_EXCL` un petit canari neuf sur la clé, le relire et le supprimer; ne jamais écraser un fichier existant.
3. **Fichiers et montages** : préciser la visibilité/lecture de `/user/app`, `/user/data`, `/system_data` et des montages PFS avec des appels en lecture seule. Pas de remount R/W ni d’écriture de DB système.
4. **JIT complet** : exécuter uniquement dans le processus sonde une fonction qui retourne une constante après `mmap(RW)` puis `mprotect(RX)`; pas d’injection dans une autre application.
5. **Matériel/Kodi/VLC** : ventilateur/ICC restent sans commande mutatrice; DVD vidéo, codecs, AudioOut, GNM/Piglet et addons Python/PRX se valident dans l’application concernée, séparément des écarts de sandbox.

Les items et méthodes de toutes les fonctions copiées dans la demande sont conservés dans le catalogue complet ci-dessus. Après chaque passe, seuls les écarts mesurés alimentent la matrice des privilèges.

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
