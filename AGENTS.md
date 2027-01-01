# 🤖 Guide pour les agents

> Version : 1.4 | Dernière mise à jour : 2027-01-02 00:41 (Europe/Paris)

## 🎯 Périmètre

Ce dépôt contient un plugin GoldHEN expérimental, des sondes comparatives et leur documentation. Le plugin est chargé uniquement pour les Title ID configurés. Ne pas activer implicitement `[default]` pour toutes les applications.

## 📚 Sources canoniques

- `README.md` : installation et aperçu utilisateur.
- `docs/BUILDING.md` : outils, compilation et artefacts.
- `docs/privilege-access-evidence.md` : résultats mesurés et pistes à vérifier.
- `SECURITY.md` : signalement privé des vulnérabilités.

Éviter de recopier ces détails dans d’autres fichiers.

## 🔎 Mesures et sécurité

- Parler de contexte GoldHEN, sandbox et identité observée; ne pas assimiler UID 0 à un accès universel.
- Comparer la même opération en modes OFF et ON. Séparer résultats mesurés, essais en attente et pistes.
- Les sondes restent bornées et sans mutation système : aucun paquet réseau envoyé, aucune écriture sur périphérique ou partition, aucun IOCTL mutateur.
- Ne pas inclure de contenu de périphérique, dump mémoire, sauvegarde ou donnée personnelle dans les rapports ou le dépôt.
- Une sonde construite n’est pas une sonde exécutée sur PS4. Ne pas transférer, installer ni lancer sur console sans instruction explicite.

## 🧪 Validation

Suivre `docs/BUILDING.md` pour le PRX. `make probes` construit les sondes; ne pas répéter des essais déjà mesurés ou inclus dans une sonde en attente. Un changement docs-only ou sonde-only ne prouve pas une compilation du PRX. Distinguer build, validation du PKG et essai réel.

## 🔀 Changements

Créer ou réutiliser une issue dédiée, travailler sur une branche et ouvrir une PR liée à cette issue. Ne pas pousser directement sur `main`. Relire le diff et exécuter les vérifications adaptées au périmètre avant fusion.
