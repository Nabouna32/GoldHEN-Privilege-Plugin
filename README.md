# Sondes GoldHEN et PS4-Kit pour PS4 11.00

Ce dépôt compare les runtimes PS4-Kit startup Off et On, puis documente le test séparé du PRX GoldHEN qui exécute le syscall 500 dans un processus cible.

## Comparaison des PKG

| PKG | Runtime PS4-Kit | Rapport sur la PS4 |
|---|---|---|
| GHPR00001 | `--goldhen-startup off` | `/data/gh_probe_startup_off.txt` |
| GHPR00002 | `--goldhen-startup on` | `/data/gh_probe_startup_on.txt` |

Les rapports initiaux Off/On n’ont pas montré de différence d’accès. Avec le PRX final créé par `create-fself`, GoldHEN le charge dans GHPR00001; le klog confirme `plugin_load returned with 0x00000000`, et la sonde Off relève UID/EUID/GID/EGID=0, voit `/mnt/usb0` et lit le fichier témoin. La configuration `[default]` est ensuite activée. L’utilisateur confirme aussi que d’autres applications démarrent avec les privilèges; leurs Title IDs et klogs ne sont pas encore consignés individuellement ici.

## Documentation de référence

La [matrice sandbox / PRX](docs/privilege-access-evidence.md) regroupe l’inventaire demandé pour Kodi/VLC, les résultats vérifiés et les limites des tests : USB, stockage, DVD/Blu-ray, températures, réseau, addons, JIT, fonctions système et décodage multimédia. Les capacités marquées non testées ne sont pas présentées comme acquises.

## État

- 🟢 PRX final chargé dans GHPR00001; plugin_load retourne 0 et la sonde Off relève UID 0.
- 🟢 L’utilisateur confirme le démarrage privilégié d’autres applications avec [default]; Title IDs et klogs détaillés restent à consigner.
- 🟢 Accès à `/mnt/usb0` et lecture du témoin confirmés dans cette sonde.
- 🟢 `plugins.ini` relu par FTP après ajout de `[default]`; l’entrée existante de yt_adblock est préservée.
- 🟢 Aucun message de diagnostic jailbreak_rc n’est émis par le PRX silencieux.
- 🟠 Température non qualifiée : la sonde actuelle n’a pas appelé les fonctions de température ni les IOCTL de `/dev/sbi`.
- ⚪ Décodage vidéo/audio, réseau multicast, lecteurs optiques, addons Kodi et opérations matérielles restent des tests séparés.
