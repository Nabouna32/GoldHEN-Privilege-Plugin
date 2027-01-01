# 🎮 GoldHEN Privilege Plugin

[![Build PRX](https://github.com/Nabouna32/GoldHEN-Privilege-Plugin/actions/workflows/build-prx.yml/badge.svg?branch=main)](https://github.com/Nabouna32/GoldHEN-Privilege-Plugin/actions/workflows/build-prx.yml)
[![Latest release](https://img.shields.io/github/v/release/Nabouna32/GoldHEN-Privilege-Plugin?display_name=tag)](https://github.com/Nabouna32/GoldHEN-Privilege-Plugin/releases)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

Plugin GoldHEN expérimental pour PS4 homebrew. Il applique le mécanisme de privilèges GoldHEN aux applications configurées par Title ID. Les sondes du dépôt comparent les accès observés avec et sans le plugin.

> [!IMPORTANT]
> Un processus avec UID 0 ne garantit pas à lui seul l’accès à chaque ressource Orbis. Seules les différences testées sont présentées comme validées. Le plugin et les résultats restent expérimentaux.

## 🧭 Parcours rapide

| Je veux… | Ouvrir |
|---|---|
| Comprendre les accès réellement différents | [Catalogue des capacités](docs/privilege-access-evidence.md) |
| Compiler le PRX ou comprendre la CI | [Guide de compilation](docs/BUILDING.md) |
| Reproduire une comparaison OFF/ON | [Méthode de comparaison](docs/privilege-access-evidence.md#-méthode-de-comparaison) |
| Examiner le code du plugin | [Sources](plugin_src/gh_auto_jailbreak/) |

## ⚙️ Ce que fait la CI

~~~mermaid
flowchart LR
    A["PR, push sur main ou lancement manuel"] --> B{"Entrées du plugin modifiées ?"}
    B -->|"Non"| C["Étape réussie, compilation ignorée"]
    B -->|"Oui"| D["Compilation sur Ubuntu hébergé"]
    D --> E["Création et vérification du PRX"]
    E --> F["Artefact téléchargeable pendant 30 jours"]
~~~

La CI tourne sur GitHub-hosted Ubuntu. Elle ne recompile que si les sources du plugin, son script, le Makefile, le verrou d’outils ou le workflow changent. Une modification limitée aux docs ou aux sondes ne déclenche pas la compilation du PRX.

Le binaire est fourni comme artefact de l’exécution Actions. Cela confirme une compilation réussie ; ce n’est ni une installation console ni un test réel sur PS4. La CI utilise des versions verrouillées d’OpenOrbis et du GoldHEN Plugin SDK. Le build local peut utiliser l’export PS4-Kit indiqué dans le guide.

Deux contrôles tournent chaque jour à 03:00 Europe/Paris : Dependabot regroupe les mises à jour des GitHub Actions ; le suivi OpenOrbis/GoldHEN ouvre ou actualise une issue unique si les pins amont changent, puis la ferme quand ils correspondent à nouveau. Tu n’as pas à surveiller les logs Actions. Le workflow ne modifie pas <code>main</code>.

## 🛠️ Compiler en local

~~~bash
export PS4_KIT_SDK="/chemin/vers/export-ps4-kit"
export GOLDHEN_SDK="/chemin/vers/GoldHEN_Plugins_SDK"
export CLANG="clang-23"
export LD="ld.lld-23"
export CREATE_FSELF="/chemin/vers/create-fself"
make plugin
~~~

La sortie finale est un fichier <code>.prx</code> sous <code>bin/gh-auto-jailbreak/&lt;run-id&gt;/</code>. Le guide explique la différence entre le PRX final et les fichiers intermédiaires.

## 📚 Documentation et limites

- [Catalogue des accès mesurés et pistes à vérifier](docs/privilege-access-evidence.md)
- [Build local, CI et artefacts](docs/BUILDING.md)
- [Contribuer et signaler un problème](CONTRIBUTING.md)
- [Issues](https://github.com/Nabouna32/GoldHEN-Privilege-Plugin/issues)
- [Discussions](https://github.com/Nabouna32/GoldHEN-Privilege-Plugin/discussions)

Les résultats du catalogue proviennent des deux sondes exécutées sur la console de test en Orbis 11.00. Ils ne constituent pas une garantie pour d’autres firmwares, modèles ou Title IDs. Les opérations d’écriture système, de modification matérielle, d’injection et de commande d’alimentation ne sont pas déclarées testées.

Le code et la documentation de ce dépôt sont publiés sous [licence MIT](LICENSE). Les outils et dépendances tiers gardent leurs propres licences.
