> Version : 1.10 | Dernière mise à jour : 2027-01-02 09:47 (Europe/Paris)

# 🔎 Accès testés avec les privilèges GoldHEN

Ce catalogue rassemble des comparaisons réalisées avec des sondes OFF et ON pour certaines opérations sur une PS4 donnée. Le plugin demande le changement de contexte via GoldHEN; le résultat ne garantit pas que toutes les restrictions du sandbox soient levées.

> [!IMPORTANT]
> Cette liste est **non exhaustive**. Orbis comporte de nombreuses politiques, appels noyau, services, pilotes, objets et ressources dont nous ne connaissons pas encore toutes les différences. Une entrée absente ne prouve ni l’autorisation ni le refus. Chaque résultat vaut uniquement pour l’opération, le firmware, le modèle, le Title ID, la configuration et la sonde indiqués. UID 0 ne signifie pas accès universel.

> [!WARNING]
> Les essais réels doivent rester bornés. Les résultats documentés ici proviennent d’opérations précises et ne démontrent pas un accès général aux ressources du système.

## 🧭 Méthode de comparaison

Comparaison sur une PS4 de test sous Orbis 11.00 : sonde OFF sans entrée de plugin, puis sonde ON avec le PRX chargé pour son Title ID. Le PRX appelle GoldHEN syscall 500, commande 2. Les sondes vérifient séparément le chargement, l’identité du processus et chaque accès.

~~~mermaid
flowchart TD
    A["Même application et opération"] --> B{"PRX chargé pour le Title ID ?"}
    B -->|"Non · OFF"| C["Exécution sans plugin"]
    B -->|"Oui · ON"| D["Exécution avec PRX GoldHEN"]
    C --> E["Comparer retour, errno ou données lues"]
    D --> E
    E --> F{"Différence reproduite ?"}
    F -->|"Oui"| G["Noter résultat et limite"]
    F -->|"Non ou incomplet"| H["Ne pas conclure à un privilège"]
~~~

### 🏷️ Légende

| Statut | Sens |
|---|---|
| 🟢 | Échec ou chemin absent en OFF, succès en ON |
| 🟡 | Nœud ou chemin accessible en ON, fonction complète à tester |
| ⚪ | Piste proposée sans preuve suffisante |

## 🗂️ Provenance des mesures conservées

Les rapports bruts v1.04 à v1.06 ont été retirés de l’arbre courant après leur synthèse et restent consultables dans l’historique Git. Les rapports v1.08 sont conservés dans docs/evidence/v1.08; les Title ID et le commit de build sont indiqués ci-dessous.

| Sonde | Commit source du rapport archivé | Fichiers d’origine | Portée retenue |
|---|---|---|---|
| v1.04 | [52485c7](https://github.com/Nabouna32/GoldHEN-Privilege-Plugin/commit/52485c7770ca2562ce19e322d623dc562cb4589a) | `docs/evidence/2027-01-01-privileges-off-v104.log`, `...on-v104.log` | Identité, USB, chemins système, températures `/dev/sbi`, TCP/80, mDNS/5353, sockets, modules et lecteur optique. Source principale des résultats historiques détaillés. |
| v1.05 | [84d9b89](https://github.com/Nabouna32/GoldHEN-Privilege-Plugin/commit/84d9b89b0c37f819b867256a700169ad23f9acf0) | `docs/evidence/2027-01-01-privileges-off-v105.log`, `...on-v105.log` | Confirmation mDNS et SSDP; contrôles optiques/chemins. Les résultats `fstatat` et Bluetooth n’étaient pas concluants. |
| v1.06 | [b479a4d](https://github.com/Nabouna32/GoldHEN-Privilege-Plugin/commit/b479a4dff71f22c5e8783d78f0fe32b0b4dbb536) | `docs/evidence/2027-01-01-privileges-off-v106.log`, `...on-v106.log` | Confirmation mDNS, SSDP, lecture UDF sur `/dev/cd0` et visibilité de `/user/app`. Base du bilan actuel. |
| v1.08 | [249f223](https://github.com/Nabouna32/GoldHEN-Privilege-Plugin/commit/249f2234e218c82d03f0ed3117a2c1ae056dc8ef) | [rapport OFF](evidence/v1.08/gh_probe_surface_off_v108_288.txt), [rapport ON](evidence/v1.08/gh_probe_surface_on_v108_292.txt) | Title ID GHPR00001 / GHPR00002. Sysctl, sockets bruts et permissions mémoire identiques; seul `/dev/sflash0` s’ouvre en ON. |
| v1.09 | Build ed41ed211326, tree=dirty au moment du build; source ensuite fusionnée par la PR #41 | [rapport OFF](evidence/v1.09/gh_probe_optical_navigation_off_v109_296.txt), [rapport ON](evidence/v1.09/gh_probe_optical_navigation_on_v109_300.txt) | Title ID GHPR00001 / GHPR00002; Blu-ray de données indiqué pour l’essai. OFF : /mnt retourne ENOENT. ON : BDMV et deux en-têtes valides; aucune playlist MPLS trouvée. |

Les premiers fichiers de `#3` ne servent pas à conclure OFF contre ON : certaines exécutions dites OFF avaient le plugin chargé par défaut ou donnaient des identités incohérentes. Ils restent dans l’historique pour la traçabilité, mais ne sont pas une preuve comparative fiable.

La sonde v1.07 regroupe les questions encore ouvertes dans une paire de PKG : bind TCP/UDP 53 et 443, lecture seule du premier secteur de `/dev/da0`, chargement d’un PRX témoin minimal, puis résolution et appel d’un export témoin par `sceKernelDlsym`. Le module n’a aucun effet de bord. Elle ne répète pas les essais déjà établis ci-dessus. Chaque rapport inclut la version, le commit, l’état de l’arbre source (`tree=clean`, `dirty` ou `unknown`) et l’identité du processus. Le build marque `dirty` si des sources suivies ou non suivies dans `Makefile`, `assets/`, `probes/` ou `scripts/build-probes.sh` diffèrent du commit. Les PKG sont compilés et validés, mais ces nouveaux essais attendent encore le lancement console.

La paire v1.08 a été lancée avec les Title ID GHPR00001 (OFF) et GHPR00002 (ON). Le seul écart observé est l’ouverture en lecture seule de `/dev/sflash0` en ON; il est décrit ci-dessous. Les opérations aux résultats identiques sont conservées dans le registre « sans différence » pour éviter de les refaire.

La sonde v1.09 inspecte les structures optiques montées sous les entrées immédiates de /mnt, sans relire les secteurs bruts. Le 2027-01-02, avec un Blu-ray de données indiqué pour l’essai, OFF s’arrête sur /mnt (ENOENT). ON trouve un répertoire BDMV; les premiers 16 octets de index.bdmv et MovieObject.bdmv correspondent à leurs signatures. Aucun fichier MPLS reconnu n’est trouvé et aucun VIDEO_TS n’est trouvé en ON. Les rapports complets sont archivés ci-dessus. Cela établit une différence d’accès aux structures montées; cela ne prouve ni lecture d’un film, ni navigation ou menus VLC. Aucun résultat identique sur une opération optique n’est établi : OFF ne peut pas inspecter les mêmes structures et l’absence de MPLS en ON ne peut pas être comparée en OFF.

## 🟢 Différences mesurées entre les sondes

| Ressource | OFF | ON | Point d’entrée et limite |
|---|---|---|---|
| Identité | UID/EUID/GID/EGID <code>1/1/1/1</code> | <code>0/0/0/0</code> | <code>getuid()</code>, <code>geteuid()</code>, <code>getgid()</code>, <code>getegid()</code>. UID 0 ne garantit pas chaque accès noyau. |
| Clé USB montée | <code>/mnt/usb0</code> absent (<code>ENOENT</code>) | Chemin visible ; 63 octets lus | Explorer avec <code>opendir()</code>/<code>readdir()</code>, ouvrir en lecture avec <code>open(O_RDONLY)</code>. Écriture et retrait à chaud non testés. |
| Arborescences système | <code>/user</code>, <code>/user/app</code>, <code>/system_data</code>, <code>/system</code>, <code>/system_ex</code> absents dans les chemins sondés | Chemins visibles ; 41 entrées sous <code>/user/app</code> | <code>stat()</code>/<code>opendir()</code>. <code>/system_data/priv/mms/app.db</code> ouverte en lecture seule, 1 octet lu. Pas d’écriture ni d’inspection complète. |
| Température CPU/SoC | <code>/dev/sbi</code> absent | Nœud ouvert ; IOCTL CPU et SoC renvoient des valeurs | CPU observé à 63 °C ; capteurs SoC 0–15 : 54–63 °C sur cette console. Les symboles <code>sceKernelGetCpuTemperature</code> et <code>sceKernelGetSocSensorTemperature</code> n’ont pas été résolus : la méthode validée est l’IOCTL. |
| TCP/80 | <code>bind()</code> retourne <code>EACCES</code> | <code>bind()</code> réussit | Socket TCP IPv4 et bind port 80. Cela ne valide pas tous les ports bas ni un serveur complet. |
| Bind mDNS UDP/5353 | Bind direct <code>EACCES</code> ; port éphémère, multicast et requête fonctionnent | Bind direct sur <code>0.0.0.0:5353</code> réussi | <code>AF_INET/SOCK_DGRAM</code>, <code>SO_REUSEADDR</code>, <code>SO_REUSEPORT</code>, puis <code>IP_ADD_MEMBERSHIP</code> à <code>224.0.0.251</code>. Une réponse DNS valide est arrivée dans les deux modes : la différence établie est le bind direct. |
| Lecteur optique brut | <code>/dev/cd0</code> absent (<code>ENOENT</code>) | Blocs de 2048 octets lus ; ancre UDF valide au LBA 256, descripteurs au LBA 32 | <code>open("/dev/cd0", O_RDONLY)</code>, puis <code>pread(fd, buf, 2048, lba * 2048)</code>. Ne prouve pas la lecture d’un film, d’un menu DVD ou Blu-ray. |
| Structures optiques montées v1.09 | opendir(/mnt) retourne ENOENT; le scan s’arrête | Un root BDMV; signatures INDX et MOBJ valides sur 16 octets; zéro MPLS reconnu | Lecture de structures d’un Blu-ray de données, pas de secteurs bruts. Ne prouve pas la lecture d’un titre ni le fonctionnement d’un menu. |

## 🟦 Opérations testées sans différence observée

Ces opérations ont été exécutées dans les deux modes avec les Title ID et la sonde indiqués. Le résultat identique est consigné pour éviter de refaire le même essai. Il ne prouve rien au-delà de cette opération et de cette configuration.

| Sonde et Title ID | Opération | Résultat OFF et ON | Limite |
|---|---|---|---|
| v1.08 · GHPR00001 / GHPR00002 | `sysctlbyname` sur `kern.ostype`, `kern.osrelease`, `hw.ncpu`, `hw.pagesize` | Les quatre appels réussissent; longueurs renvoyées 8, 14, 4 et 4 octets | Valeurs non consignées; seules ces quatre clés ont été testées. |
| v1.08 · GHPR00001 / GHPR00002 | Créer puis fermer un socket brut ICMP et un socket de route | Création et fermeture réussies pour les deux types | Aucun paquet envoyé ou reçu; cela ne valide aucun échange réseau. |
| v1.08 · GHPR00001 / GHPR00002 | `mmap` RWX, puis `mmap` RW et `mprotect` vers RX | Toutes les allocations, transitions et libérations réussissent | Aucun octet écrit et aucun code exécuté; cela ne teste pas un JIT. |
| v1.08 · GHPR00001 / GHPR00002 | Ouverture en lecture seule de `/dev/sflash1`, `/dev/sflash2`, `/dev/uhid0`, `/dev/uhid1`, `/dev/icc` | Tous les chemins retournent `ENOENT` dans les deux modes | Absence constatée dans cette configuration; aucune fonction de ces périphériques n’a été testée. |

## 🟡 Nœuds visibles, fonction complète à vérifier

| Ressource | Observation ON | Limite |
|---|---|---|
| <code>/dev/icc_fan</code> | <code>stat</code>, <code>access</code> et ouverture réussis ; absent en OFF | Aucun IOCTL ni réglage du ventilateur testé. |
| <code>/dev/wlanbt</code> | Visible et ouvert ; absent en OFF | Aucun appairage, échange Bluetooth ou HID testé. |
| <code>/dev/da0</code> | Ouvert en lecture seule ; absent en OFF | Aucun secteur lu. Ne prouve pas l’accès aux partitions internes, NOR ou NVS. |
| <code>/dev/sflash0</code> | Absent en OFF (<code>ENOENT</code>); ouvert puis fermé en lecture seule en ON | Aucun contenu lu ni IOCTL appelé; l’ouverture seule ne prouve pas la lecture de la mémoire flash. |

## 🌡️ Exemple : températures via <code>/dev/sbi</code>

Ces IOCTL ont été mesurés sur la console testée. Vérifier les retours avant d’utiliser les valeurs et revérifier les IDs sur un autre matériel.

~~~c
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
        /* cpu_celsius contient la valeur renvoyée en degrés Celsius. */
    }

    soc_temperature_request soc = { .sensor_id = 0, .temperature = -1 };
    if (ioctl(fd, SBI_GET_SOC_TEMPERATURE, &soc) == 0) {
        /* soc.temperature contient la valeur du capteur demandé. */
    }
    close(fd);
}
~~~

Référence complémentaire : [PS4 Dev Wiki — IOCTL](https://www.psdevwiki.com/ps4/IOCTL).

## 🧪 Pistes non exhaustives à tester

Ces capacités sont des pistes, pas des résultats. Comparer la même opération en OFF et ON. Privilégier la lecture seule et ne pas traiter UID 0 comme une preuve suffisante.

| Domaine | Questions à vérifier | Approche prudente |
|---|---|---|
| Stockage/montages | Écriture USB, <code>/user/data</code>, quotas, sauvegardes, trophées, PFS, <code>/mnt/sandbox/pfsmnt</code>, UFS/exFAT, montages SMB/NFS | Commencer par <code>stat</code>, <code>statfs</code> et lecture seule. Canari neuf seulement si un test d’écriture est nécessaire. |
| Disques/médias | DVD-Video avec VIDEO_TS/IFO; playlists MPLS et contenu STREAM Blu-ray; fonctionnement des menus VLC. La sonde v1.09 a déjà vérifié l’accès BDMV et les signatures index/MovieObject. | Utiliser un média de test fourni par l’utilisateur; lecture seule. Ne pas répéter l’accès brut à /dev/cd0 ni les signatures déjà confirmées. |
| Fan/ICC/LED/alimentation | IOCTL <code>/dev/icc_fan</code>/<code>/dev/icc</code>, seuil, LED, buzzer, veille, redémarrage, extinction | Inventorier d’abord. Pas de commandes mutatrices ou d’alimentation depuis une sonde automatique. |
| Réseau | Ports bas, multicast, SSDP, DNS, interfaces/routes, POSIX vs <code>libSceNet</code>, raw ICMP, WoL, SMB/NFS, VPN | Mesurer bind, options et échange séparément. Ouvrir un socket ne prouve pas qu’un protocole fonctionne. |
| Symboles/PRX | <code>dlsym</code>, <code>sceKernelDlsym</code>, patch <code>sys_dynlib_dlsym</code>, <code>sceKernelLoadStartModule</code>, addons Kodi, dépendances, ABI, Fake-SELF | Tester un export connu puis un PRX témoin minimal. Le chargement de ce plugin par GoldHEN ne prouve pas le chargement d’un addon par une app. |
| Mémoire/processus | JIT, <code>mmap(PROT_EXEC)</code>, <code>mprotect()</code>, <code>ptrace</code>, mémoire et threads d’autres processus | Garder les essais d’exécution dans un processus enfant contrôlé. Pas d’injection dans jeu, Kodi, VLC ou ShellUI. |
| USB/Bluetooth/HDMI | <code>/dev/ugen*</code>, <code>/dev/uhid*</code>, télécommandes IR, claviers, manettes tierces, HDMI-CEC | La présence d’un nœud ne prouve pas son utilisation. Tester lecture non mutatrice avant une commande. |
| Kodi/VLC/multimédia | Addons Python et binaires Orbis, <code>libSceVideodec2</code>, <code>libSceAjm</code>, GNM/GNMX, Mesa/Vulkan/Piglet, DVD, passthrough audio | Tester dans l’app avec un média connu et les logs backend. UID 0 ne prouve ni l’accélération ni la compatibilité des addons. |
| Noyau/services | <code>sceAuthId</code>, capabilities, <code>sysctl</code>, priorités CPU, DB système, IPC, lancement d’apps, notifications | Séparer lecture et modification ; éviter toute écriture système ou manipulation de processus externes. |

## 📖 Références techniques

- [GoldHEN Plugin SDK](https://github.com/GoldHEN/GoldHEN_Plugins_SDK)
- [GoldHEN Plugins Repository — installation par titre](https://github.com/GoldHEN/GoldHEN_Plugins_Repository)
- [OpenOrbis <code>create-fself</code> — PRX final via <code>-lib</code>](https://github.com/OpenOrbis/create-fself)
- [PS4 Dev Wiki — IOCTL](https://www.psdevwiki.com/ps4/IOCTL)

## 🔄 Règle de mise à jour

Inscrire chaque opération exécutée dans le registre correspondant : différence mesurée, résultat identique ou résultat incomplet. Garder les essais identiques dans **Opérations testées sans différence observée** et ne pas les refaire, sauf changement explicite de firmware, modèle, Title ID, opération ou conditions. Ajouter une capacité à **Différences mesurées** uniquement si la même opération a été tentée en OFF et ON et que les retours diffèrent. Garder les idées non testées dans **Pistes non exhaustives**.
