# 🎮 GoldHEN Privilege Plugin

[![Build PRX](https://github.com/Nabouna32/GoldHEN-Privilege-Plugin/actions/workflows/build-prx.yml/badge.svg?branch=main)](https://github.com/Nabouna32/GoldHEN-Privilege-Plugin/actions/workflows/build-prx.yml)
[![Latest release](https://img.shields.io/github/v/release/Nabouna32/GoldHEN-Privilege-Plugin?display_name=tag)](https://github.com/Nabouna32/GoldHEN-Privilege-Plugin/releases)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

Plugin GoldHEN expérimental pour PS4. Il s’active uniquement pour les applications explicitement déclarées par Title ID dans la configuration du Plugin Loader.

> [!IMPORTANT]
> Un chargement réussi du plugin ou un UID 0 ne garantit pas l’accès à toutes les ressources de la console. Consulte le catalogue pour les différences réellement mesurées et leurs limites.

## Installation

1. Télécharge `gh_auto_jailbreak.prx` depuis la [dernière release](https://github.com/Nabouna32/GoldHEN-Privilege-Plugin/releases/latest).
2. Copie le fichier dans `/data/GoldHEN/plugins/`.
3. Dans `/data/GoldHEN/plugins.ini`, ajoute une entrée sous le Title ID de l’application voulue :

```ini
[TON_TITLE_ID]
/data/GoldHEN/plugins/gh_auto_jailbreak.prx
```

4. Ferme puis relance l’application pour que GoldHEN charge le plugin.

N’ajoute que les Title ID concernés. Sans entrée pour une application, le plugin ne lui est pas appliqué.

## Résultats et documentation

Les sondes ont été exécutées sur une PS4 sous Orbis 11.00. Elles montrent notamment une différence d’identité et de bind UDP 5353 entre OFF et ON. SSDP répond dans les deux modes. Ces observations ne démontrent pas que toutes les fonctions système sont disponibles.

- [Catalogue des résultats mesurés et des limites](docs/privilege-access-evidence.md)
- [Compilation et récupération du PRX](docs/BUILDING.md)
- [Contribuer ou signaler un problème](CONTRIBUTING.md)

Le dépôt et sa première release restent expérimentaux. Les résultats peuvent varier selon le firmware et la configuration GoldHEN.
