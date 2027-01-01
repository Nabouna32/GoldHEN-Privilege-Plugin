# Catalogue des privilèges GoldHEN sur PS4

Ce dépôt compare les mêmes sondes dans deux modes : sans PRX et avec le PRX GoldHEN chargé par Title ID. Le catalogue des accès réellement différenciés, des méthodes d’utilisation et des pistes non validées est dans [docs/privilege-access-evidence.md](docs/privilege-access-evidence.md).

## Résultat principal

Les différences mesurées concernent l’identité du processus, plusieurs chemins système, l’USB, la température via `/dev/sbi`, TCP/80, le bind direct mDNS/5353 et l’accès brut à `/dev/cd0`. Chaque ligne du catalogue donne l’opération essayée et sa limite. SSDP répond dans les deux modes; les compteurs 18/20 ne prouvent pas un effet de privilège.

## Construire

- `make probes` compile et valide les deux PKG de sonde.
- `make plugin` compile le PRX GoldHEN final avec `create-fself`.
- Procédure complète de build, de transfert du `.prx` et de configuration par Title ID : [docs/BUILDING.md](docs/BUILDING.md).

Les traces brutes des sondes ne sont pas conservées dans le dépôt; les résultats utiles et les limites sont résumés dans le catalogue.