# Catalogue des capacités système avec et sans PRX GoldHEN

## Portée et lecture des statuts

Comparaison réalisée sur la PS4 de test en Orbis 11.00 avec deux PKG identiques : `GHPR00001` sans PRX et `GHPR00002` avec `gh_auto_jailbreak.prx` chargé par Title ID. Le PRX appelle `sys_sdk_jailbreak` (GoldHEN, syscall 500 / commande 2); aucun `libjbc` n’est utilisé. Dans ces essais, l’identité passe de UID/GID 1 à UID/GID 0.

Les statuts décrivent uniquement ce qui a été essayé sur cette console :

- 🟢 **Différence validée** : l’opération échoue ou le chemin manque sans PRX, et réussit avec PRX.
- 🟡 **Accès partiel** : le nœud ou le chemin est visible/ouvert, mais la fonction complète n’a pas été testée.
- ↔ **Pas de différence observée** : testé dans les deux modes avec un résultat comparable; ce n’est pas une capacité réservée au PRX.
- ⚪ **À tester** : piste citée, sans résultat suffisant pour conclure.

## Différences validées ou partielles

| Ressource | Sans PRX | Avec PRX | Comment l’utiliser / limite | État |
|---|---|---|---|---|
| Identité du processus | UID/EUID/GID/EGID `1/1/1/1` | `0/0/0/0` | Lire avec `getuid()`, `geteuid()`, `getgid()`, `getegid()`. Cela confirme l’identité du processus; cela ne garantit pas chaque opération noyau. | 🟢 |
| Clé USB montée | `/mnt/usb0` absent (`ENOENT`); le fichier témoin n’est pas ouvrable | `/mnt/usb0` visible; lecture de 63 octets du témoin réussie | Parcourir avec `opendir()`/`readdir()`, puis ouvrir les médias avec `open(path, O_RDONLY)` et lire avec `read()`. Écriture, démontage/retrait à chaud et tous les formats de volume ne sont pas validés. | 🟢 |
| Arborescences système et applications | `/user`, `/user/app`, `/system_data`, `/system`, `/system_ex` absents dans les chemins testés | Ces chemins sont visibles; `/user/app` contient 41 entrées dans le test 01.06 | `stat()`/`opendir()` pour explorer. `/system_data/priv/mms/app.db` a été ouverte en lecture seule et un octet a été lu. Aucune écriture ni lecture des données de toutes les applications n’a été faite. | 🟢 |
| Températures CPU et SoC | `/dev/sbi` absent; les symboles température recherchés sont introuvables | `/dev/sbi` s’ouvre; les deux IOCTL retournent des valeurs Celsius | Voir l’exemple C ci-dessous. CPU observé à 63 °C; les capteurs SoC testés (IDs 0–15) ont renvoyé 54–63 °C. Les appels symboliques `sceKernelGetCpuTemperature` et `sceKernelGetSocSensorTemperature` n’ont pas été résolus; la méthode validée est l’IOCTL. | 🟢 |
| TCP port 80 | `bind()` échoue avec `EACCES` | `bind()` réussit | Créer un socket TCP IPv4 et faire `bind()` sur le port 80. Cela valide seulement la réservation de ce port, pas un serveur HTTP complet ni tous les ports inférieurs à 1024. | 🟢 |
| Réservation mDNS UDP/5353 | Bind direct échoue `EACCES`; bind éphémère, adhésion multicast et envoi de requête réussissent | Bind direct sur UDP/5353 réussit | Créer `AF_INET/SOCK_DGRAM`, activer `SO_REUSEADDR` et `SO_REUSEPORT`, binder `0.0.0.0:5353`, puis rejoindre `224.0.0.251` avec `IP_ADD_MEMBERSHIP`. Une réponse DNS valide a été reçue dans les deux modes : la différence établie est le bind direct, pas la découverte mDNS elle-même. | 🟢 |
| Lecteur optique brut | `/dev/cd0` absent (`ENOENT`) | Lecture de blocs de 2048 octets réussie; ancre UDF valide au LBA 256, chaîne VDS lue au LBA 32 | `open("/dev/cd0", O_RDONLY)` puis `pread(fd, buf, 2048, lba * 2048)`. La sonde a trouvé les descripteurs UDF attendus; elle n’a pas validé la lecture d’un film, d’un menu DVD ou d’un Blu-ray. | 🟢 |
| `/dev/icc_fan` | Nœud absent | `stat`, `access` et ouverture réussissent | Seule l’ouverture a été essayée. Aucun IOCTL de ventilateur ni changement de seuil n’a été effectué. | 🟡 |
| `/dev/wlanbt` | Nœud absent | Nœud visible et ouverture réussie | Cela ne valide ni Bluetooth fonctionnel, ni appairage, ni HID. `/dev/bt` et le nom `/dev/ugen0.2` ont été observés dans les deux modes; pas de différence établie pour eux. | 🟡 |
| `/dev/da0` | Nœud absent | `stat`/ouverture en lecture seule réussissent | Aucun secteur n’a été lu. `/dev/ada0` reste absent. Ne pas conclure à l’accès aux partitions internes, à la NOR ou à la NVS. | 🟡 |

### Exemple mesuré : lecture des températures via `/dev/sbi`

```c
#include <fcntl.h>
#include <stdint.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define SBI_GET_CPU_TEMPERATURE 0x4004A501UL
#define SBI_GET_SOC_TEMPERATURE 0xC008A502UL

typedef struct {
    int32_t sensor_id;
    int32_t temperature;
} soc_temperature_request;

int fd = open("/dev/sbi", O_RDONLY | O_NONBLOCK);
if (fd >= 0) {
    int32_t cpu_celsius = -1;
    if (ioctl(fd, SBI_GET_CPU_TEMPERATURE, &cpu_celsius) == 0) {
        /* cpu_celsius est la valeur renvoyée en degrés Celsius */
    }

    soc_temperature_request soc = { .sensor_id = 0, .temperature = -1 };
    if (ioctl(fd, SBI_GET_SOC_TEMPERATURE, &soc) == 0) {
        /* soc.temperature est la valeur du capteur demandé */
    }
    close(fd);
}
```

Vérifier le retour de `open()` et de chaque `ioctl()` avant d’utiliser les valeurs. Sur la console testée, les IDs 0–15 répondaient; le nombre de capteurs peut changer selon le matériel. Les codes sont également répertoriés dans la [référence IOCTL PS4 Dev Wiki](https://www.psdevwiki.com/ps4/IOCTL).

## Essais qui ne montrent pas un gain de privilège

- **SSDP/UPnP UDP 1900 :** bind, adhésion multicast et réponses HTTP 200 observés dans les deux modes. Les compteurs 18 OFF / 20 ON viennent d’un seul essai; ils ne démontrent pas un droit supplémentaire.
- **Socket raw ICMP :** création réussie dans les deux modes; aucun paquet ICMP envoyé.
- **`getifaddrs()` :** retourne `EOPNOTSUPP` dans les deux modes.
- **`/dev/bt` et liste de `/dev/ugen0.2` :** présents dans les deux modes; aucun contrôle HID testé.
- **Transition mémoire RW vers RX :** `mprotect(PROT_EXEC)` a réussi dans le test sans PRX; aucun buffer généré n’a été exécuté. Le JIT n’est donc pas une différence démontrée.
- **`kern.ostype`, `kern.osrelease`, `hw.ncpu` :** lecture disponible dans les deux modes; retirée du catalogue des différences.

## Pistes conservées, non déclarées disponibles

Ces idées viennent des propositions de test précédentes. Elles restent ⚪ tant qu’un appel précis n’a pas été essayé dans les deux modes.

| Domaine | Piste | Prochain test sûr / limite à respecter |
|---|---|---|
| Stockage | Écriture USB, `/user/data`, quotas, toutes les données d’apps, sauvegardes et trophées | Écriture avec canari neuf seulement si nécessaire; aucune donnée existante à remplacer. La lecture de `/user/app` et d’un octet de `app.db` ne prouve pas l’accès complet aux comptes ou applications. |
| Montages | PFS, `/mnt/sandbox/pfsmnt`, UFS/exFAT, ISO, SMB/NFS montés par le noyau, remount `/system` en R/W | D’abord inspection en lecture seule (`stat`, `statfs`, lecture d’un média connu). Aucun remount ou montage système n’a été validé. |
| Disques et sécurité | Lecture de secteurs `/dev/da0`, `/dev/ada0`, Blu-ray/DVD complet, NOR, NVS, `/dev/sflash*`, SAMU/PFS | `/dev/da0` a seulement été ouvert en lecture seule. Pas de lecture de partitions sensibles, pas de clés et aucune écriture de flash/NVS. |
| Ventilateur et ICC | IOCTL `/dev/icc_fan`, `/dev/icc`, LED, buzzer, veille, alimentation et extinction | Le nœud `/dev/icc` était absent; le ventilateur a seulement été ouvert. Aucun IOCTL mutateur ou commande d’alimentation à exécuter dans une sonde automatique. |
| USB, Bluetooth, HDMI | `/dev/ugen*`, `/dev/uhid*`, manettes tierces, IR, CEC, pairing et HID Bluetooth | Les noms listés ne prouvent pas l’ouverture ni le fonctionnement. Tester d’abord une lecture non mutatrice d’un nœud précis; aucun pairing, rapport HID ou commande CEC n’a été fait. |
| Réseau | Autres ports bas, DNS externe/personnalisé, interfaces/routes, sockets POSIX vs `libSceNet`, raw ICMP/Wake-on-LAN, tun/tap/VPN, SMB/NFS applicatif | Seul TCP/80 montre un refus OFF/acceptation ON. SSDP marche dans les deux modes; ICMP n’a pas envoyé de paquet; DNS, WoL, VPN et transferts SMB/NFS ne sont pas validés. |
| Résolution de symboles | `dlsym`, `sceKernelDlsym`, patch `sys_dynlib_dlsym` | Les symboles de température cités n’ont pas été trouvés; ce résultat ne teste pas le patch de résolution d’autres symboles. Résoudre un export connu séparément du chargement d’un module. |
| Chargement dynamique | `sceKernelLoadStartModule`, chargement de PRX/addons Kodi, dépendances, ABI et Fake-SELF | Le Plugin Loader GoldHEN charge ce PRX d’amorçage par Title ID. Cela ne prouve pas qu’une application puisse charger un addon PRX téléchargé. `dlopen` non pris en charge par le runtime n’est pas un test de `sceKernelLoadStartModule`. Utiliser un PRX témoin minimal, sans effet de bord. |
| JIT et processus | Exécution après `mmap`/`mprotect`, `ptrace`, mémoire d’un autre processus, injection | Aucun code JIT exécuté et aucun autre processus ciblé. Si testé, rester dans un processus enfant créé par la sonde; aucune injection dans jeu, Kodi, VLC ou ShellUI. |
| Noyau et services | `sceAuthId`/`sceCaps`, écriture `sysctl`, syscall >500, `nmount`, priorité/affinité CPU, notifications, installation PKG, lancement d’apps, IPC et veille | Seuls UID/GID sont observés; AuthId/Caps ne sont pas lus. Aucune modification noyau, base de données système, installation silencieuse, IPC ou commande de puissance n’a été validée. |
| Mémoire et GPU bas niveau | DirectMemory, mémoire contiguë/réservée, mode Neo, `kexec`, MMIO et registres GPU | Aucune allocation spéciale, lecture MMIO, exécution de kernel ou accès mémoire physique n’a été testée. L’UID 0 ne prouve pas l’accès. |
| Kodi/VLC et multimédia | Python/addons, codecs binaires Orbis, `libSceVideodec2`, `libSceAjm`, GNM/GNMX, Mesa/Vulkan/Piglet, DVD et passthrough audio | À tester dans Kodi/VLC avec un média connu et les logs du backend. Le PRX et UID 0 ne prouvent pas l’accélération vidéo/audio, la compatibilité des addons ni le rendu graphique. |

## Règle de mise à jour

Ajouter une capacité au tableau « Différences validées ou partielles » uniquement quand une sonde exécute la même opération en OFF et ON et que les résultats montrent une différence. Si les deux modes réussissent, garder au plus une note courte dans « Essais qui ne montrent pas un gain »; ne pas la présenter comme un privilège.

## Références de format et de chargement

- [GoldHEN Plugin SDK](https://github.com/GoldHEN/GoldHEN_Plugins_SDK)
- [GoldHEN Plugins Repository : installation et configuration par titre](https://github.com/GoldHEN/GoldHEN_Plugins_Repository)
- [OpenOrbis `create-fself` : `-out` intermédiaire OELF et `-lib` PRX final](https://github.com/OpenOrbis/create-fself)