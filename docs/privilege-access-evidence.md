# 🔎 Tests comparatifs des accès Orbis après sortie du sandbox

Ce document rassemble des observations faites par les sondes OFF et ON. Le PRX demande à GoldHEN de sortir du sandbox le processus ciblé; il ne contient pas de fonctions dédiées à l’USB, aux températures, au réseau ou aux disques. Les ressources visibles après cette étape relèvent du comportement de GoldHEN et d’Orbis. Une mise à jour du PRX ne crée pas de nouveaux types d’accès.

> [!WARNING]
> Les accès privilégiés peuvent endommager des données ou perturber le système. Les exemples ci-dessous sont en lecture seule. La sonde ne modifie pas les données système, le ventilateur, un autre processus ou l’alimentation.

## 🧭 Méthode de comparaison

Comparaison sur une PS4 de test, Orbis 11.00, avec les sondes OFF (sans entrée de plugin) et ON (PRX chargé pour le Title ID). Le PRX utilise l’interface GoldHEN syscall 500, commande 2. Aucun <code>libjbc</code>. Le chargement du PRX, l’identité du processus et chaque opération d’accès sont vérifiés séparément. Les mesures ci-dessous décrivent les sondes; elles ne sont pas des fonctionnalités ajoutées par une version du PRX.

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

## 🟡 Nœuds visibles, fonction complète à vérifier

| Ressource | Observation ON | Limite |
|---|---|---|
| <code>/dev/icc_fan</code> | <code>stat</code>, <code>access</code> et ouverture réussis ; absent en OFF | Aucun IOCTL ni réglage du ventilateur testé. |
| <code>/dev/wlanbt</code> | Visible et ouvert ; absent en OFF | Aucun appairage, échange Bluetooth ou HID testé. |
| <code>/dev/da0</code> | Ouvert en lecture seule ; absent en OFF | Aucun secteur lu. Ne prouve pas l’accès aux partitions internes, NOR ou NVS. |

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

## 🧪 Pistes restantes à tester

Ces capacités sont des pistes, pas des résultats. Comparer la même opération en OFF et ON. Privilégier la lecture seule et ne pas traiter UID 0 comme une preuve suffisante.

| Domaine | Questions à vérifier | Approche prudente |
|---|---|---|
| Stockage/montages | Écriture USB, <code>/user/data</code>, quotas, sauvegardes, trophées, PFS, <code>/mnt/sandbox/pfsmnt</code>, UFS/exFAT, montages SMB/NFS | Commencer par <code>stat</code>, <code>statfs</code> et lecture seule. Canari neuf seulement si un test d’écriture est nécessaire. |
| Disques/médias | Lecture complète DVD/Blu-ray, secteurs de <code>/dev/da0</code>/<code>/dev/ada0</code>, partitions, NOR/NVS, <code>/dev/sflash*</code> | Lecture seule ; ne jamais écrire dans une partition ou mémoire flash pour une sonde. |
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

Ajouter une capacité à **Différences mesurées** uniquement si la même opération a été tentée en OFF et ON et que les retours montrent une différence. Garder les idées non testées dans **Pistes restantes**. Ne pas documenter comme capacité un résultat identique entre les modes.
