# 🎮 GoldHEN Privilege Plugin

PRX GoldHEN qui sort du sandbox le processus d’une application ciblée par Title ID et lui applique les privilèges GoldHEN.

## Installation

1. Télécharge [gh_auto_jailbreak.prx](https://github.com/Nabouna32/GoldHEN-Privilege-Plugin/releases/latest) et copie-le dans `/data/GoldHEN/plugins/`.
2. Dans `/data/GoldHEN/plugins.ini`, ajoute le chemin sous le Title ID voulu :

```ini
[TON_TITLE_ID]
/data/GoldHEN/plugins/gh_auto_jailbreak.prx
```

3. Relance l’application.

## Sortie de l’application

Le plugin conserve la sauvegarde créée par la commande 2 et tente de restaurer les credentials avec la commande 3 à la sortie normale du processus. Le callback `module_stop` fournit une seconde voie de nettoyage lors du déchargement du PRX. Une terminaison forcée peut empêcher l’exécution de ces callbacks.

## Essais et documentation

Les sondes vérifient les accès disponibles avec les privilèges GoldHEN sur Orbis. Le [catalogue](docs/privilege-access-evidence.md) rassemble les résultats et les procédures de test.

- [Compilation du PRX](docs/BUILDING.md)
- [Contribuer ou signaler un problème](CONTRIBUTING.md)
- [Licence MIT](LICENSE)
