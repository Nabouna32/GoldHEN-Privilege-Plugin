# Sondes GoldHEN et PS4-Kit pour PS4 11.00

Ce dépôt compare l’effet du flag de démarrage GoldHEN du runtime PS4-Kit et d’un plugin PRX chargé dans une application.

## 🧪 Comparaison visée

Les deux PKG compilent le même fichier **probes/probe_startup.c**. Ils tentent tous deux d’ouvrir le même fichier témoin et enregistrent les retours dans un rapport distinct.

| PKG | Runtime PS4-Kit | Rapport |
| --- | --- | --- |
| **GHPR00001** | **--goldhen-startup off** | **/data/gh_probe_startup_off.txt** |
| **GHPR00002** | **--goldhen-startup on** | **/data/gh_probe_startup_on.txt** |

Avec **on**, le constructeur du runtime PS4-Kit appelle le syscall 500, commande 2, avant **main()**. Avec **off**, ce constructeur est retiré de l’objet runtime lié à la sonde. Le code de la sonde ne fait aucun appel GoldHEN lui-même.

Le plugin **gh_auto_jailbreak.prx** constitue le troisième état de l’essai : lorsqu’il est chargé dans un titre, il appelle **sys_sdk_jailbreak** dans le processus qui le charge. Le test doit établir si cela modifie le résultat de la sonde construite avec le démarrage GoldHEN désactivé.

## 🔧 Compilation dans WSL

La compilation utilise le SDK exporté de PS4-Kit, son checkout source existant, LLVM 23.1.8, le GoldHEN Plugin SDK, **create-fself**, **create-gp4** et **PkgTool.Core**. Le runtime **off** est produit par **toolchain/export-sdk.py runtime --goldhen-startup off** dans un emplacement WSL ext4; le build assemble un overlay léger du SDK avec cet objet et réutilise les autres fichiers par liens symboliques.

    export PS4_KIT_SDK="$HOME/dev/toolchains/ps4-kit"
    export PS4_KIT_SOURCE="$HOME/dev/projects/ps4-kit"
    export PS4_KIT_RUNTIME_OFF="$HOME/dev/build/goldhen-probes/runtime-off"
    export GOLDHEN_SDK="/mnt/c/dev/tools/GoldHEN_Plugins_SDK"
    export PKGTOOL="$HOME/dev/build/goldhen-probes/tools/pkgtool-fixed/PkgTool.Core"
    export CREATE_GP4="$HOME/dev/build/goldhen-probes/tools/bin/linux/create-gp4"
    export CREATE_FSELF="$HOME/dev/build/host-tools/bin/create-fself"
    export PATH="$HOME/dev/toolchains/llvm-23.1.8/bin:$HOME/dev/build/host-tools/bin:$PATH"

    make

Les commandes ciblées sont **make probes** et **make plugin**. Les fichiers générés se trouvent dans **bin/goldhen-probes/** :

| Artefact | Emplacement |
| --- | --- |
| PKG runtime démarrage désactivé | **packages/IV0000-GHPR00001_00-GHPRPLAIN0000000.pkg** |
| PKG runtime démarrage activé | **packages/IV0000-GHPR00002_00-GHPRSDK000000000.pkg** |
| Plugin GoldHEN | **plugins/gh_auto_jailbreak.prx** |

## 🎮 Protocole console

La validation structurelle de PkgTool ne prouve pas que les applications démarrent sur PS4. Aucun résultat de lancement console n’est encore enregistré.

1. Installer les deux PKG et préparer un fichier témoin à **/data/GoldHEN/plugins/.gh_probe_canary**.
2. Sans le plugin, lancer les deux sondes et relever rapports et klog. Cela compare le flag de démarrage **off** et **on**.
3. Charger le PRX uniquement pour le titre **GHPR00001** dans **plugins.ini**, relancer la sonde **off**, puis comparer son rapport avec le résultat sans plugin.
4. Charger ensuite le PRX uniquement pour **GHPR00002** et relever le résultat de la sonde **on**.
5. Comparer les retours de **open()**, **errno**, les octets lus et le résultat annoncé par le plugin.

Ne pas placer ce PRX dans la section globale **[default]**. Cette comparaison cherche à déterminer si le plugin agit sur le processus de la sonde qui ne lance pas elle-même le syscall 500. Un succès sur un fichier accessible normalement ne prouve pas à lui seul une sortie de sandbox.

## ✅ État

- 🟢 Les deux binaires sont construits depuis le même source de sonde.
- 🟢 Le runtime du PKG **GHPR00001** est construit avec **--goldhen-startup off**.
- 🟢 Le runtime du PKG **GHPR00002** utilise le SDK exporté avec **--goldhen-startup on**.
- 🟢 Les deux PKG passent **PkgTool.Core pkg_validate**.
- 🟢 Le PRX est généré avec **create-fself**.
- ⚪ Démarrage et comportement sur PS4 11.00 : à vérifier.
