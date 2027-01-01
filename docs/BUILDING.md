# Compilation et mise en place

Ce guide distingue le build des sondes PKG du build du plugin GoldHEN. Les deux utilisent PS4-Kit, mais le plugin nécessite aussi le GoldHEN Plugin SDK. Les commandes écrivent dans des dossiers de sortie datés et refusent de remplacer un build existant.

## Sondes OFF/ON

Depuis WSL, définir les outils déjà installés :

```bash
export PS4_KIT_SDK=/home/benjamin/dev/toolchains/ps4-kit
export PS4_KIT_SOURCE=/home/benjamin/dev/projects/ps4-kit
export OPENORBIS=/home/benjamin/dev/build/goldhen-probes-v105-openorbis
export PKGTOOL=/home/benjamin/dev/build/goldhen-probes/tools/pkgtool-fixed/PkgTool.Core
export CREATE_FSELF=/home/benjamin/dev/toolchains/ps4-kit-create-fself/2984120f46a613444792d600b8682973970bf2f3/bin/create-fself
export CLANG=/home/benjamin/dev/toolchains/llvm-23.1.8/bin/clang-23
cd /mnt/c/dev/projects/PluginGoldhen
make probes
```

`OPENORBIS` doit contenir `bin/linux/create-gp4` et les modules runtime attendus par le packaging PS4-Kit. Le script appelle l’export runtime, compile la sonde 01.06 une fois par mode, crée les PKG et exécute `pkg_validate` sur chacun. Les sorties sont sous `bin/goldhen-probes-v2/<run-id>/packages/`; les intermédiaires sont sous `build/goldhen-probes-v2/<run-id>/`. `make` lance la même cible `probes`.

## Plugin GoldHEN

Le plugin se compile séparément. `GOLDHEN_SDK` doit être le checkout du GoldHEN Plugin SDK avec `include/Common.h`, `source/GoldHEN.c`, `source/Syscall.c` et `crt/crtprx.c`.

```bash
export PS4_KIT_SDK=/home/benjamin/dev/toolchains/ps4-kit
export GOLDHEN_SDK=/mnt/c/dev/tools/GoldHEN_Plugins_SDK
export CLANG=/home/benjamin/dev/toolchains/llvm-23.1.8/bin/clang-23
export LD=/home/benjamin/dev/toolchains/llvm-23.1.8/bin/ld.lld-23
export CREATE_FSELF=/home/benjamin/dev/build/host-tools/bin/create-fself
cd /mnt/c/dev/projects/PluginGoldhen
make plugin
```

La sortie installable est `bin/gh-auto-jailbreak/<run-id>/gh_auto_jailbreak.prx`. Le `.elf` et le `.oelf` sont des intermédiaires. Le Plugin Loader doit recevoir le `.prx` final créé par `create-fself`; transférer le `.oelf` provoquait auparavant le rejet `0x80020008`.

## Build vérifié dans WSL

`make plugin` a réussi avec les outils indiqués ci-dessus et a produit le PRX final `bin/gh-auto-jailbreak/20270101T063658Z-21454/gh_auto_jailbreak.prx` (53 456 octets, SHA-256 `7c266071d17ba6227bcdf4c4b08a69460c2081ff207971d7ee96a3da15f8d436`). La chaîne `jailbreak_rc` est absente du binaire. Ce nouveau fichier n’a pas été transféré sur la console. `bash -n` sur les scripts et `make -n` sur les deux cibles passent aussi.
## Déploiement du PRX

1. Transférer le `.prx` final vers `/data/GoldHEN/plugins/gh_auto_jailbreak.prx`.
2. Sauvegarder le `plugins.ini` actif avant modification.
3. Ajouter le chemin du plugin uniquement sous les Title IDs voulus. Pour les sondes, garder `GHPR00001` absent et mettre l’entrée sous `GHPR00002`. Kodi et VLC utilisent leurs sections exactes. Ne pas ajouter `[default]` pour préserver le témoin OFF.
4. Relancer l’application ciblée afin que GoldHEN charge sa section. Vérifier le chargement dans klog et l’effet dans le rapport de la sonde; le plugin ne journalise pas `jailbreak_rc`.

Le modèle de configuration est [`config/plugins.ini.probe-test`](../config/plugins.ini.probe-test). La configuration réelle de la console peut contenir d’autres entrées : les préserver lors d’une mise à jour.

## Recette historique

La recette de `plugin_src/gh_auto_jailbreak/Makefile` a été supprimée après validation, car elle dépendait de `common/plugin_common.c`, qui n’existe pas dans ce dépôt. La cible racine `make plugin` est maintenant la seule recette documentée pour compiler le PRX.

## Vérification rapide

```bash
bash -n scripts/build-probes.sh
bash -n scripts/build-plugin.sh
make -n probes
make -n plugin
```

`make -n` affiche les commandes sans compiler ni modifier les sorties.