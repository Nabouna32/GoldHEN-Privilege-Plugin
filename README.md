# Sondes GoldHEN et PS4-Kit pour PS4 11.00

Ce dépôt compare les runtimes PS4-Kit GoldHEN startup Off et On avec la même sonde de chemins et de fonctions système.

## 🧪 Comparaison

| PKG | Runtime PS4-Kit | Rapport |
| --- | --- | --- |
| GHPR00001 | --goldhen-startup off | /data/gh_probe_startup_off.txt |
| GHPR00002 | --goldhen-startup on | /data/gh_probe_startup_on.txt |

Avec On, le constructeur du runtime PS4-Kit appelle le syscall 500, commande 2, avant main(). Avec Off, le constructeur est retiré du runtime lié à la sonde. La sonde elle-même ne déclenche pas la commande 2.

Voir [les résultats des sondes et la matrice des accès](docs/privilege-access-evidence.md) pour les deux rapports PS4 et l’état des affirmations réseau, matériels et Kodi.\n\n## 🔎 Mesures en lecture seule

Chaque rapport relève :

- UID, EUID, GID et EGID ;
- existence, métadonnées et lecture des répertoires /app0, /savedata0, /data, /mnt, /mnt/usb0 à /mnt/usb7, /mnt/sandbox/pfsmnt, /user, /user/app, /system_data et /system_data/priv/mms/app.db ;
- ouverture en lecture seule et non bloquante des nœuds /dev/sbi, /dev/icc_fan, /dev/icc, /dev/cd0, /dev/da0 et /dev/ada0, sans lecture de secteurs ni ioctl ;
- lecture du témoin USB existant /mnt/usb0/probe_result_normal.txt ;
- une lecture CPU et une lecture SoC via sceKernelGetCpuTemperature et sceKernelGetSocSensorTemperature, résolues à l’exécution ;
- lecture de kern.osrelease et hw.ncpu ;
- tentative d’allocation mémoire RW puis de protection RX ; le code n’est jamais exécuté.

L’accès à /mnt/usbN reste le témoin principal de sortie de sandbox. Les relevés /dev, /user, /system_data, température, sysctl et mmap permettent de localiser plus finement les différences entre Off et On.

La sonde ne modifie aucun fichier USB, aucune partition, le ventilateur, l’ICC ou un autre processus. Elle ne lance pas de montage, d’ioctl matériel, d’écriture brute ou de ptrace. Les capteurs sont interrogés une fois, sans boucle.

## 🎮 Procédure console

1. Laisser la clé USB connectée et confirmer que /mnt/usb0/probe_result_normal.txt existe.
2. Sans PRX de test actif, lancer GoldHEN Startup Off (GHPR00001), puis récupérer /data/gh_probe_startup_off.txt.
3. Dans les mêmes conditions, lancer GoldHEN Startup On (GHPR00002), puis récupérer /data/gh_probe_startup_on.txt.
4. Comparer les retours et errno des chemins, des nœuds /dev, des capteurs et de mmap RX. Le résultat attendu pour l’accès USB est : Off bloqué, On capable de voir le montage et lire le témoin.
5. Si les deux rapports concordent, conserver les rapports complets : ils montrent si le blocage reste sur les chemins, les appareils, les capteurs ou mmap.

Le test du PRX reste séparé. Ne pas l’activer pendant cette comparaison de base.

## 🌡️ Température

Les homebrews PS4 exposent la lecture de la température APU via une fonction système. Les deux appels ajoutés sont ponctuels. Un signalement GoldHEN concerne des crashes pendant la surveillance répétée des capteurs syscon; la sonde ne fait aucun polling ni réglage de ventilateur. Les mesures de chemins et d’appareils sont vidées dans le rapport avant les appels de capteur.

Références : [PS4 Temperature](https://www.gamebrew.org/index.php?title=PS4_Temperature), [GoldHEN issue 318](https://github.com/GoldHEN/GoldHEN/issues/318).

## 🔧 Compilation WSL

La compilation utilise le checkout source PS4-Kit, LLVM 23.1.8, le GoldHEN Plugin SDK, create-fself, le packager standard du Kit et PkgTool.Core. Le runtime On doit venir des sources actuelles, pas d’un ancien kit-core.o.

    export PS4_KIT_SDK="$HOME/dev/toolchains/ps4-kit"
    export PS4_KIT_SOURCE="$HOME/dev/projects/ps4-kit"
    export OPENORBIS="$HOME/dev/projects/Kodi-PS4/build/piers-rc2/sdk-candidates/openorbis-release/OpenOrbis/PS4Toolchain"
    export PKGTOOL="$HOME/dev/build/goldhen-probes/tools/pkgtool-fixed/PkgTool.Core"
    export CREATE_FSELF="$HOME/dev/build/host-tools/bin/create-fself"
    export PATH="$HOME/dev/toolchains/llvm-23.1.8/bin:$HOME/dev/build/host-tools/bin:$PATH"

    make probes

## ✅ État

- 🟢 Une source commune conserve la comparaison Off/On.
- 🟢 La sonde couvre USB, répertoires système, appareils, température, sysctl et mmap RX.
- 🟢 Les deux PKG ont été compilés depuis PS4-Kit main 990f0f6, validés par PkgTool.Core et vérifiés après transfert.
- 🔴 Les rapports console Off/On sont identiques : UID/EUID=1, /mnt/usb0–7 ENOENT, température non résolue.
- ⚪ Le résultat/errno du syscall 500 du constructeur reste à exposer pour isoler l’échec.
- 🟠 La lecture hw.ncpu est mal formatée dans cette version de la sonde; voir les rapports bruts et la matrice.
