# 🎮 GoldHEN Privilege Plugin

[![Build PRX](https://github.com/Nabouna32/GoldHEN-Privilege-Plugin/actions/workflows/build-prx.yml/badge.svg?branch=main)](https://github.com/Nabouna32/GoldHEN-Privilege-Plugin/actions/workflows/build-prx.yml)
[![Latest release](https://img.shields.io/github/v/release/Nabouna32/GoldHEN-Privilege-Plugin?display_name=tag)](https://github.com/Nabouna32/GoldHEN-Privilege-Plugin/releases)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

Plugin GoldHEN expérimental pour PS4. Pour les applications sélectionnées par Title ID, le PRX demande à GoldHEN de sortir le processus du sandbox. Les accès observés ensuite dépendent de GoldHEN et d’Orbis.

> [!IMPORTANT]
> Le PRX ne fournit pas de fonctions USB, température, réseau ou disque. Le catalogue présente des observations de sondes après la sortie du sandbox; il ne décrit pas des accès ajoutés par le plugin.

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

Le catalogue compare des sondes avec et sans le PRX sur une PS4 sous Orbis 11.00. Il consigne les accès observés après l’intervention de GoldHEN, avec leurs limites. Une mise à jour du plugin ne crée pas de nouveaux types d’accès Orbis.

- [Catalogue des résultats mesurés et des limites](docs/privilege-access-evidence.md)
- [Compilation et récupération du PRX](docs/BUILDING.md)
- [Contribuer ou signaler un problème](CONTRIBUTING.md)

Le dépôt et sa première release restent expérimentaux. Les résultats peuvent varier selon le firmware et la configuration GoldHEN.
