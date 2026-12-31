# Sondes GoldHEN et PS4-Kit pour PS4 11.00

Ce dépôt compare les runtimes PS4-Kit GoldHEN startup Off et On avec la même sonde de chemins et de fonctions système.

## 🧪 Comparaison

| PKG | Runtime PS4-Kit | Rapport |
| --- | --- | --- |
| GHPR00001 | --goldhen-startup off | /data/gh_probe_startup_off.txt |
| GHPR00002 | --goldhen-startup on | /data/gh_probe_startup_on.txt |

Le PKG Off sert aussi à tester le PRX GoldHEN expérimental. Son premier lancement sous `[GHPR00001]` a confirmé `jailbreak_rc=0`, UID/EUID/GID/EGID à 0 et la lecture du témoin USB. La PS4 est maintenant configurée avec le PRX dans `[default]`, afin que GoldHEN tente de le charger pour tous les titres pris en charge; les prochains lancements des autres titres restent à confirmer par klog. Le résultat complet est consigné dans [la matrice des accès](docs/privilege-access-evidence.md).

Voir [les résultats des sondes et la matrice des accès](docs/privilege-access-evidence.md) pour les deux rapports PS4 et l’état des affirmations réseau, matériels et Kodi.\n\n## 🌡️ Température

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

- 🟢 Les rapports de base Off/On ont été récupérés et conservés.
- 🟢 Le PRX GoldHEN est chargé pour GHPR00001 : klog `jailbreak_rc=0`, `plugin_load exit successful`.
- 🟢 Avec le PRX sur GHPR00001, le rapport Off indique UID/EUID/GID/EGID=0, voit `/mnt/usb0` et lit le témoin USB.\n- 🟠 Le PRX est maintenant dans `[default]`; la réussite sur les autres titres reste à confirmer.
- 🟠 Les températures ne sont pas qualifiées : les symboles recherchés restent introuvables dans la sonde.
- 🟠 Quelques nœuds `/dev` et `/app0` restent absents dans la vue de ce processus.
- ⚪ Le PKG Startup On n’a pas été relancé dans cette passe; la réussite du test PRX est déjà démontrée par Startup Off.
