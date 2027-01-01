# 🎮 GoldHEN Privilege Plugin

PRX GoldHEN expérimental qui change le contexte de privilèges du processus d’une application ciblée par Title ID.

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

Les sondes comparent des opérations ciblées en modes OFF et ON. Le [catalogue](docs/privilege-access-evidence.md) rassemble les résultats et les procédures.

> [!WARNING]
> Un UID 0 ne garantit pas l’accès à toutes les ressources Orbis. Les résultats dépendent du firmware, du modèle et du Title ID; le catalogue est non exhaustif.

- [Compilation du PRX](docs/BUILDING.md)
- [Contribuer ou signaler un problème](CONTRIBUTING.md)
- [Signaler une vulnérabilité](SECURITY.md)
- [Licence MIT](LICENSE)
