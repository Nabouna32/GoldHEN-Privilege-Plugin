# Sondes GoldHEN et PS4-Kit pour PS4 11.00

Ce dépôt compare les runtimes PS4-Kit startup Off et On, puis documente le test séparé du PRX GoldHEN qui exécute le syscall 500 dans un processus cible.

## Comparaison des PKG

| PKG | Runtime PS4-Kit | Rapport sur la PS4 |
|---|---|---|
| GHPR00001 | `--goldhen-startup off` | `/data/gh_probe_startup_off.txt` |
| GHPR00002 | `--goldhen-startup on` | `/data/gh_probe_startup_on.txt` |

Les rapports initiaux Off/On n’ont pas montré de différence d’accès. Ensuite, le PRX GoldHEN a été chargé dans GHPR00001 : klog `jailbreak_rc=0`; la sonde a relevé UID/EUID/GID/EGID=0, vu `/mnt/usb0` et lu le fichier témoin. La PS4 a ensuite été configurée pour charger le PRX depuis `[default]`. Les autres titres restent à confirmer par leurs klogs.

## Documentation de référence

La [matrice sandbox / PRX](docs/privilege-access-evidence.md) regroupe l’inventaire demandé pour Kodi/VLC, les résultats vérifiés et les limites des tests : USB, stockage, DVD/Blu-ray, températures, réseau, addons, JIT, fonctions système et décodage multimédia. Les capacités marquées non testées ne sont pas présentées comme acquises.

## État

- 🟢 PRX chargé et syscall 500 retourné avec succès dans GHPR00001.
- 🟢 Accès à `/mnt/usb0` et lecture du témoin confirmés dans cette sonde.
- 🟢 `plugins.ini` relu par FTP après ajout de `[default]`; l’entrée existante de yt_adblock est préservée.
- 🟠 Chargement du PRX dans d’autres titres à confirmer.
- 🟠 Température non qualifiée : la sonde actuelle n’a pas appelé les fonctions de température ni les IOCTL de `/dev/sbi`.
- ⚪ Décodage vidéo/audio, réseau multicast, lecteurs optiques, addons Kodi et opérations matérielles restent des tests séparés.
