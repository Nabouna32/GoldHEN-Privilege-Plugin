# Prototype de sondes GoldHEN pour PS4 11.00

Ce dépôt contient un plugin PRX expérimental et deux sondes homebrew. Le but est de comparer l'accès à un fichier témoin avant et après l'appel de jailbreak GoldHEN dans le processus concerné.

## Comportement des binaires

- `probe_plain` n'appelle pas le syscall GoldHEN 500.
- `probe_sdk` appelle `sys_sdk_jailbreak` depuis son propre processus.
- `gh_auto_jailbreak.prx` appelle `sys_sdk_jailbreak` quand GoldHEN charge le plugin dans un titre.

Les deux sondes lisent `/data/GoldHEN/plugins/.gh_probe_canary` et écrivent leur rapport dans `/data/gh_probe_plain.txt` ou `/data/gh_probe_sdk.txt`. Un retour réussi sur un fichier accessible normalement ne prouve pas une sortie de sandbox.

## Compilation dans WSL

La compilation utilise le SDK exporté de PS4-Kit, LLVM 23.1.8, le GoldHEN Plugin SDK, `create-fself`, `create-gp4` et `PkgTool.Core`. Aucun artefact précompilé n'est stocké dans Git.

Définir les chemins des outils déjà installés, puis lancer `make` :

```bash
export PS4_KIT_SDK="$HOME/dev/toolchains/ps4-kit"
export GOLDHEN_SDK="/mnt/c/dev/tools/GoldHEN_Plugins_SDK"
export PKGTOOL="$HOME/dev/build/goldhen-probes/tools/pkgtool-fixed/PkgTool.Core"
export CREATE_GP4="$HOME/dev/build/goldhen-probes/tools/bin/linux/create-gp4"
export CREATE_FSELF="$HOME/dev/build/host-tools/bin/create-fself"
export PATH="$HOME/dev/toolchains/llvm-23.1.8/bin:$HOME/dev/build/host-tools/bin:$PATH"

make
```

Les commandes ciblées sont `make probes` et `make plugin`. Les fichiers générés se trouvent dans `bin/goldhen-probes/` :

| Artefact | Emplacement |
| --- | --- |
| PKG sans appel de jailbreak | `packages/IV0000-GHPR00001_00-GHPRPLAIN0000000.pkg` |
| PKG avec appel du SDK GoldHEN | `packages/IV0000-GHPR00002_00-GHPRSDK000000000.pkg` |
| Plugin GoldHEN | `plugins/gh_auto_jailbreak.prx` |

## Essai sur console

Le résultat de compilation et la validation structurelle de PkgTool ne prouvent pas que les binaires démarrent sur PS4. Aucun résultat de lancement réel n'est encore enregistré.

1. Installer les deux PKG et créer un fichier témoin avec un contenu distinct à `/data/GoldHEN/plugins/.gh_probe_canary`.
2. Lancer `GHPR00001` avec le plugin désactivé et relever le rapport et les lignes klog.
3. Configurer le plugin uniquement dans la section `[GHPR00001]` de `plugins.ini`, puis relancer `GHPR00001` et relever les mêmes valeurs.
4. Lancer `GHPR00002` sans plugin pour observer l'appel explicite du SDK dans la sonde.
5. Comparer les retours du syscall, `open()`, `errno` et le contenu du rapport.

Ne pas placer ce plugin dans la section globale `[default]` : le test doit rester limité à l'application homebrew de sonde. Le plugin agit dans le processus où GoldHEN le charge; il ne démontre pas à lui seul l'élévation d'autres applications ou services.

## État actuel

- 🟢 Les deux sondes ont été compilées et empaquetées sous WSL avec PS4-Kit.
- 🟢 PkgTool valide les deux PKG et peut en extraire leur contenu.
- 🟢 Le PRX a été compilé et créé avec `create-fself`.
- ⚪ Démarrage des PKG et comportement du plugin sur PS4 11.00 : à vérifier.
