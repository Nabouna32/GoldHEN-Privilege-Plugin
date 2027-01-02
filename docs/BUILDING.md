> Version : 1.09 | Dernière mise à jour : 2027-01-02 09:17 (Europe/Paris)

# 🧰 Compiler et récupérer le plugin

Ce guide décrit le build local, la compilation automatisée et la récupération du <code>.prx</code> final. La compilation ne valide pas le fonctionnement sur console.

## 🧱 Build local sous Linux ou WSL

### 🧩 Prérequis

| Outil | Version / contenu requis |
|---|---|
| Export PS4-Kit | Dossier avec <code>link.x</code>, <code>include/</code> et <code>lib/</code> |
| GoldHEN Plugin SDK | Checkout contenant <code>include/Common.h</code>, <code>source/GoldHEN.c</code>, <code>source/Syscall.c</code> et <code>crt/crtprx.c</code> |
| Clang et LLD | Même version majeure, compatibles avec l’export choisi |
| <code>create-fself</code> | Outil Linux capable de produire un PRX avec l’option <code>-lib</code> |

### 🧾 Commandes

Adapter uniquement les chemins aux outils installés sur la machine :

~~~bash
export PS4_KIT_SDK="/path/to/ps4-kit-export"
export GOLDHEN_SDK="/path/to/GoldHEN_Plugins_SDK"
export CLANG="/path/to/clang"
export LD="/path/to/ld.lld"
export CREATE_FSELF="/path/to/create-fself"

make plugin
~~~

Le script refuse d’écraser un build existant. Il génère un dossier de build et un dossier de sortie distincts. Pour choisir les emplacements :

~~~bash
PLUGIN_BUILD_DIR="/tmp/gh-plugin-build" \
PLUGIN_OUTPUT_DIR="/tmp/gh-plugin-output" \
make plugin
~~~

Le fichier à utiliser avec le Plugin Loader est le **PRX final**. L’ELF et l’OELF sont des intermédiaires, pas le plugin à installer.

## 🧪 Construire les sondes comparatives

Les sondes OFF/ON sont des PKG séparés. make probes reconstruit la paire v1.08 historique. La commande make probes-v109 construit la paire optique v1.09, avec la même sonde dans les deux PKG et les TitleID GHPR00001 (OFF) et GHPR00002 (ON).

### 🧩 Prérequis

Réutiliser un export PS4-Kit et son dépôt source, l’archive OpenOrbis extraite, PkgTool, Clang/LLD et create-fself. Le chemin OpenOrbis doit désigner sa racine complète, avec samples/ et bin/linux/create-gp4.

### 🧾 Commandes

~~~bash
export PS4_KIT_SDK="/path/to/ps4-kit-export"
export PS4_KIT_SOURCE="/path/to/ps4-kit"
export OPENORBIS="/path/to/OpenOrbis-PS4-Toolchain"
export PKGTOOL="/path/to/PkgTool.Core"
export CLANG="/path/to/clang"
export CREATE_FSELF="/path/to/create-fself"

make probes
~~~

Le script produit les deux PKG et les valide avec PkgTool dans des dossiers uniques sous build/ et bin/. Il refuse d’écraser un dossier existant. Les variables PROBE_BUILD_DIR et PROBE_OUTPUT_DIR permettent de choisir d’autres chemins. La compilation et la validation du PKG ne remplacent pas un essai réel sur PS4; la CI ne lance pas ces sondes. La v1.09 inspecte uniquement les structures montées VIDEO_TS et BDMV, lit au plus 16 octets d’en-tête par fichier IFO/MPLS retenu, et ne lit pas les secteurs bruts. Elle ne lance pas BD-J et ne prouve pas la navigation/menu dans VLC.

## 🤖 CI GitHub-hosted

| Élément | Comportement |
|---|---|
| Runner | <code>ubuntu-26.04</code> hébergé par GitHub |
| Déclencheurs | PR vers <code>main</code>, push sur <code>main</code>, lancement manuel |
| Compilation | Seulement si <code>plugin_src/</code>, <code>scripts/build-plugin.sh</code>, <code>Makefile</code>, <code>ci/toolchain.lock.json</code> ou le workflow CI change |
| SDK | OpenOrbis v0.5.4 et GoldHEN Plugin SDK verrouillés dans [<code>ci/toolchain.lock.json</code>](../ci/toolchain.lock.json) |
| Contrôle d’intégrité | SHA-256 de l’archive OpenOrbis vérifié avant extraction |
| Résultat | <code>gh_auto_jailbreak.prx</code>, téléversé dans l’exécution Actions pendant 30 jours |
| Permissions | Lecture seule du dépôt ; aucun secret ou accès à une console |

Les PR docs-only et les changements limités aux sondes démarrent le job pour fournir le check obligatoire de protection de main. Seule l’étape légère de détection des fichiers s’exécute; elle saute le téléchargement des SDK, make plugin, le checksum et l’upload. Le check vert signifie « build non nécessaire », pas « PRX compilé ». Le lancement manuel force une compilation.

### 🧪 Version de la CI

La CI utilise OpenOrbis v0.5.4 et LLVM/Clang 18, avec les versions fixées dans [`ci/toolchain.lock.json`](../ci/toolchain.lock.json) pour reproduire le build. Ce choix correspond à l’unique archive publiée pour OpenOrbis v0.5.4, [`toolchain-llvm-18.tar.gz`](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/tag/v0.5.4); le pipeline amont documente une construction jusqu’à LLVM 18. Clang 23 n’est pas établi comme incompatible, mais il n’est pas validé avec ce sysroot dans ce dépôt. Passer la CI à 23 demanderait de vérifier le build et l’artefact avec une toolchain OpenOrbis correspondante avant de changer le verrou.

## 📦 Télécharger l’artefact

1. Ouvrir l’onglet **Actions** du dépôt.
2. Choisir une exécution réussie de **GoldHEN PRX CI**.
3. Télécharger l’artefact <code>gh-auto-jailbreak-prx-&lt;commit&gt;</code>.
4. Vérifier la somme SHA-256 affichée dans les logs de l’étape **Record PRX checksum**.

Les artefacts Actions expirent après 30 jours. Pour une distribution durable, publier une GitHub Release avec une version et des notes après validation du build et du test console. La CI ne publie pas automatiquement une release.

## ✅ Avant de fusionner un changement de build

- [ ] Le workflow Actions passe sur une modification du plugin.
- [ ] Un changement docs-only ne télécharge pas la toolchain et ne lance pas <code>make plugin</code>.
- [ ] L’artefact contient un <code>.prx</code> non vide, et le hash est présent dans les logs.
- [ ] Le test sur console est décrit séparément du résultat de compilation.
- [ ] Le catalogue des privilèges distingue les résultats mesurés des pistes.

## 🔒 Portée du build

La compilation ne prouve pas que le plugin a été chargé par GoldHEN, qu’il a agi pour un Title ID donné ou que toutes les ressources système sont accessibles. Ces points nécessitent une validation console et des sondes indépendantes ; voir le [catalogue](privilege-access-evidence.md).
