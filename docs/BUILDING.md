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
export CLANG="/path/to/clang-23"
export LD="/path/to/ld.lld-23"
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

### 🧪 Toolchains locales et CI

Le build local de PS4-Kit utilise son export préparé avec LLVM/Clang 23.1.8; garde Clang et LLD de la même version majeure que cet export. La CI n’a pas accès à cet export privé/non publié : elle utilise OpenOrbis v0.5.4 et LLVM/Clang 18, la version de l’archive verrouillée dans `ci/toolchain.lock.json`. Ce sont deux couples SDK/compilateur vérifiés séparément, pas une promesse de binaires identiques. Clang 23 n’apporte pas de changement nécessaire au PRX dans le build CI; passer la CI à 23 demanderait de changer aussi l’archive OpenOrbis et de revalider la combinaison.

Pour faire évoluer l’environnement CI, mettre à jour le tag et le SHA-256 OpenOrbis dans le verrou, puis vérifier un build complet. Le commit du GoldHEN Plugin SDK est également mis à jour explicitement. Les changements de versions de GitHub Actions sont proposés par Dependabot.

## 📦 Télécharger l’artefact

1. Ouvrir l’onglet **Actions** du dépôt.
2. Choisir une exécution réussie de **GoldHEN PRX CI**.
3. Télécharger l’artefact <code>gh-auto-jailbreak-prx-&lt;commit&gt;</code>.
4. Vérifier la somme SHA-256 affichée dans les logs de l’étape **Record PRX checksum**.

Les artefacts Actions expirent après 30 jours. Pour une distribution durable, publier une GitHub Release avec une version et des notes après validation du build et du test console. La CI ne publie pas automatiquement une release.

## 🕒 Mises à jour automatiques

Dependabot contrôle chaque jour les références GitHub Actions à **03:00 Europe/Paris** et regroupe les mises à jour en une PR. Un workflow planifié à la même heure compare aussi le dernier release OpenOrbis (y compris le digest de l’archive) et le commit de la branche principale du GoldHEN Plugin SDK avec le verrou local. En cas d’écart, il ouvre ou actualise une issue unique **[Toolchain] Update available**. Quand les pins correspondent à nouveau à l’amont, il ferme cette issue. Les logs Actions ne sont donc pas nécessaires pour voir qu’une mise à jour attend une revue.

Le contrôle amont ne modifie pas <code>main</code> et ne crée pas de PR automatique : l’issue sert de rappel durable. Après vérification d’un nouvel export ou commit, actualiser <code>ci/toolchain.lock.json</code> dans une PR ; la CI PRX compile alors le candidat. Cette étape de revue évite qu’un changement SDK soit promu sans build réussi.

Le dépôt n’a pas de dépendances npm, Python ou Go déclarées localement. Les versions des toolchains téléchargées par la CI sont donc verrouillées dans le fichier JSON et révisées explicitement. Les heures planifiées suivent l’heure d’été/hiver ; GitHub peut retarder un workflow en période de charge.

## ✅ Avant de fusionner un changement de build

- [ ] Le workflow Actions passe sur une modification du plugin.
- [ ] Un changement docs-only ne télécharge pas la toolchain et ne lance pas <code>make plugin</code>.
- [ ] L’artefact contient un <code>.prx</code> non vide, et le hash est présent dans les logs.
- [ ] Le test sur console est décrit séparément du résultat de compilation.
- [ ] Le catalogue des privilèges distingue les résultats mesurés des pistes.

## 🔒 Portée du build

La compilation ne prouve pas que le plugin a été chargé par GoldHEN, qu’il a agi pour un Title ID donné ou que toutes les ressources système sont accessibles. Ces points nécessitent une validation console et des sondes indépendantes ; voir le [catalogue](privilege-access-evidence.md).
