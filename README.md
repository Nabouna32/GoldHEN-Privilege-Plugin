# Sondes GoldHEN et PS4-Kit pour PS4 11.00

Ce dépôt compare l’effet du flag de démarrage GoldHEN du runtime PS4-Kit et d’un plugin PRX chargé dans une application.

## 🧪 Comparaison visée

Les deux PKG compilent le même fichier **probes/probe_startup.c**. Ils lisent /mnt/usb0/probe_result_normal.txt, un fichier déjà présent sur la clé montée, sans le modifier. Il faut laisser la clé connectée et vérifier que ce chemin existe avant chaque lancement.

| PKG | Runtime PS4-Kit | Rapport |
| --- | --- | --- |
| **GHPR00001** | **--goldhen-startup off** | **/data/gh_probe_startup_off.txt** |
| **GHPR00002** | **--goldhen-startup on** | **/data/gh_probe_startup_on.txt** |

Avec **on**, le constructeur du runtime PS4-Kit appelle le syscall 500, commande 2, avant **main()**. Avec **off**, ce constructeur est retiré de l’objet runtime lié à la sonde. Le code de la sonde ne fait aucun appel GoldHEN lui-même.

Le plugin **gh_auto_jailbreak.prx** constitue le troisième état de l’essai : lorsqu’il est chargé dans un titre, il appelle **sys_sdk_jailbreak** dans le processus qui le charge. Le test doit établir si cela modifie le résultat de la sonde construite avec le démarrage GoldHEN désactivé.

## 🔧 Compilation dans WSL

La compilation utilise le checkout source PS4-Kit pour générer les runtimes Off et On séparément, LLVM 23.1.8, le GoldHEN Plugin SDK, create-fself, le packager standard du Kit et PkgTool.Core. Le runtime On ne doit pas réutiliser le kit-core.o du SDK installé avant la correction.

    export PS4_KIT_SDK="$HOME/dev/toolchains/ps4-kit"
    export PS4_KIT_SOURCE="$HOME/dev/projects/ps4-kit"
    export PS4_KIT_RUNTIME_OFF="$HOME/dev/build/goldhen-probes/runtime-off"
    export PS4_KIT_RUNTIME_ON="$HOME/dev/build/goldhen-probes/runtime-on-source"
    export OPENORBIS="$HOME/dev/projects/Kodi-PS4/build/piers-rc2/sdk-candidates/openorbis-release/OpenOrbis/PS4Toolchain"
    export GOLDHEN_SDK="/mnt/c/dev/tools/GoldHEN_Plugins_SDK"
    export PKGTOOL="$HOME/dev/build/goldhen-probes/tools/pkgtool-fixed/PkgTool.Core"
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

Le témoin est le fichier existant /mnt/usb0/probe_result_normal.txt. Le test ne modifie pas la clé USB. GoldHEN annonce son serveur klog sur le port TCP **3232**.

1. Installer les deux PKG mis à jour depuis /data/pkg. Laisser la clé USB connectée et vérifier que le chemin témoin existe.
2. Sans activer de PRX de test, lancer **GoldHEN Startup Off (GHPR00001)**. Après le retour à l’accueil, récupérer /data/gh_probe_startup_off.txt.
3. Lancer **GoldHEN Startup On (GHPR00002)** sans modifier la clé. Récupérer /data/gh_probe_startup_on.txt.
4. Comparer open_fd, open_errno, read_n et data. Off doit échouer à ouvrir le chemin si la sandbox bloque /mnt/usb0; On doit le lire si le syscall 500 lève effectivement cette restriction.
5. Le test précédent sur /data/GoldHEN/plugins/.gh_probe_canary est écarté : Off pouvait déjà le lire, donc ce chemin ne distinguait pas la sandbox.

## ✅ État

- 🟢 Les deux binaires sont construits depuis le même source de sonde.
- 🟢 Le runtime du PKG **GHPR00001** est construit avec **--goldhen-startup off**.
- 🟢 Le runtime On est compilé depuis les sources actuelles et son kit-core.o contient le constructeur syscall 500, commande 2.
- 🟢 Les PKG ont été validés par PkgTool et transférés dans /data/pkg.
- 🔴 Les rapports de la première build donnaient ENOENT avec Off et On : la sonde On utilisait un ancien SDK sans constructeur GoldHEN.
- ⚪ Comparaison USB des PKG corrigés : à relancer après installation des fichiers transférés.
- ⚪ Le PRX et le test plugin restent séparés de cette comparaison de base.
