# 🤝 Contribuer

Le dépôt est maintenu par une seule personne. Les retours publics sont bienvenus ; les changements passent par une pull request pour conserver une trace claire.

## 🐛 Signaler un problème

- Pour un défaut reproductible, ouvrir une issue avec le modèle **Bug report**.
- Pour une question ou une idée générale, utiliser les [Discussions](https://github.com/Nabouna32/GoldHEN-Privilege-Plugin/discussions).
- Ne pas joindre de sauvegarde, dump mémoire, identifiant personnel ou données privées de console.
- Pour signaler une vulnérabilité en privé, suivre [SECURITY.md](SECURITY.md), pas une issue publique.

## 🔧 Proposer un changement

1. Créer une branche depuis <code>main</code>.
2. Décrire le problème ou le résultat attendu dans la PR.
3. Indiquer si les sources du PRX ou seulement la documentation changent.
4. Pour une modification de code, fournir la version des outils et le résultat de <code>make plugin</code>.
5. Séparer clairement compilation hôte, chargement du plugin et test réel sur PS4.
6. Mettre à jour le catalogue si une comparaison OFF/ON a produit une nouvelle différence reproductible.

La CI compile le PRX quand ses entrées changent. Les modifications docs-only n’entraînent pas un build.

## 🧪 Qualité des résultats

Une capacité n’est « validée » que si la même opération a été testée dans les deux modes. Décrire les retours, limites et modèle/firmware. Ne pas présenter UID 0, l’ouverture d’un nœud ou un symbole résolu comme preuve d’une fonctionnalité complète.
