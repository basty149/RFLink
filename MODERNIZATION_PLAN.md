# Plan de modernisation

Ce plan vise a moderniser progressivement le firmware RFLink sans modifier son
comportement radio pendant les premieres etapes.

Chaque etape est volontairement independante et doit pouvoir etre realisee dans
une branche ou une pull request separee. Les commandes presentes dans ce document
sont des objectifs de validation, pas une garantie que les outils correspondants
existent encore au moment de l'implementation.

## Tableau recapitulatif

| Etape | Objectif | Risque principal | Validation principale | Realisee |
|---|---|---|---|---|
| 1 | Stabiliser les builds et automatiser les validations | Regression sur une cible | Compilation des trois environnements | [ ] |
| 2 | Creer une base de tests RF reproducible | Faux positifs ou vecteurs incomplets | Tests de capture et de decodage | [ ] |
| 3 | Encapsuler les donnees radio temporaires | Couplage avec les plugins existants | Compilation AVR/ESP sans changement de protocole | [ ] |
| 4 | Rendre les bufferisations serie/MQTT sans depassement | Perte de commandes ou incompatibilite | Tests de limites et de caracteres invalides | [ ] |
| 5 | Transformer MQTT/Wi-Fi en reconnexion non bloquante | Perte temporaire de la connectivite | Tests avec reseau disponible puis indisponible | [ ] |
| 6 | Simplifier l'integration des plugins | Duplication ou numerotation incoherente | Ajout pilote d'un plugin dans les deux variantes | [ ] |
| 7 | Nettoyer les formats historiques et les captures `Pulses` | Modification involontaire du protocole debug | Comparaison avant/apres des sorties de debug | [ ] |
| 8 | Corriger les operations temporelles sensibles | Debordement des compteurs ou timing incorrect | Tests longue duree et sur les limites millis/micros | [ ] |
| 9 | Deplacer les gros exemples hors des fichiers source | Modifications ergonomiques uniquement | Build complet sans regression | [ ] |

## Etape 1 - Stabiliser les builds et automatiser les validations

### Objectif

Verifier que chaque modification produit un firmware compilable pour toutes les
cibles configurees.

### Travaux

- Ajouter un workflow de compilation pour `arduino_uno`, `arduino_mega` et
  `doitESP32`.
- Rendre les versions PlatformIO et les dependances reproductibles.
- Detecter les avertissements nouveaux ou les echecs de liaison.
- Archiver les statistiques utiles de taille lorsque le runner le permet.
- Ajouter un nettoyage propre avant les builds reproductibles.

### Livrables

- Configuration CI/versionnee.
- Procedure de build locale documentee.
- Journal des changements de taille memoire pour les trois environnements.

### Critere de fin

Une modification sur une branche est consideree validee lorsqu'un push ou une
pull request declenche les trois builds et que ceux-ci passent.

```powershell
pio run -e arduino_uno
pio run -e arduino_mega
pio run -e doitESP32
```

## Etape 2 - Creer une base de tests RF reproductible

### Objectif

Remplacer une partie de la validation uniquement materielle par des vecteurs RF
rejouables.

### Travaux

- Inventorier les captures existantes dans `Plugin_001.c`, y compris les lignes
  `Pulses(uSec)=`.
- Extraire un petit jeu de vecteurs representatifs des protocoles courants,
  retransmissions, paquets trop longs et signaux inconnus.
- Introduire une API pure ou un jeu de fonctions permettant de passer une liste
  de durees a un decodeur.
- Conserver les valeurs originales comme valeurs attendues pour un test
  registre/detalle.
- Ajouter au moins un test de redecodage pour chaque modification de protocole.

### Livrables

- Repertoire de tests avec les fichiers sources des vecteurs.
- Runner local et CI.
- Documentation du format des vecteurs.

### Critere de fin

Chaque vecteur encode la duree d'impulsion, la longueur du paquet, le plugin
attendu et la sortie RFLink attendue. Aucun test ne depend d'un appareil RF
physique.

## Etape 3 - Encapsuler les donnees radio temporaires

### Objectif

Reduire l'utilisation directe de variables et structures globales dans les
modules qui manipulent les signaux.

### Travaux

- Definir les obligations exactes des structures `RawSignal`, `SignalCRC`,
  `SignalHash` et `RepeatingTimer`.
- Introduire progressivement des fonctions d'acces ou une petite structure de
  contexte.
- Conserver des aliases temporaires si necessaire pour ne pas casser tous les
  plugins lors de la premiere migration.
- Eviter l'allocation dynamique sur les cibles AVR.
- Verifier que les plugins continuent de recevoir les memes valeurs brutes.

### Livrables

- Un contexte radio versionne ou un ensemble d'API explicites.
- Regles documentees concernant la duree de vie des structures.
- Adaptation minimale des plugins concernes.

### Critere de fin

Les modules radio ne manipulent plus directement des variables globales
sans fonction d'acces. Les tests RF donnent les memes sorties qu'avant.

## Etape 4 - Rendre les bufferisations serie/MQTT sans depassement

### Objectif

Supprimer les chemins potentiellement dangereux lors de la reception de
commandes longues ou de charges MQTT mal formees.

### Travaux

- Remplacer les copies implicites par une fonction de copie bornée qui retourne
  vrai ou faux selon le resultat.
- Garantir qu'un buffer recu par MQTT contient toujours sa position NUL.
- Ajouter des limites explicites pour les commandes et les longueurs d'entree.
- Decliner clairement les donnees tronquees ou invalides.
- Conserver l'echo RFLink existant pour les commandes valides.
- Ajouter des tests unitaires autour des limites exactes des buffers.

### Livrables

- API commune de lecture/copie.
- Tests des tailles minimale, maximale et excessive.
- Comportement documente pour les erreurs d'entree.

### Critere de fin

Toute entree serie ou MQTT de taille superieure a la capacite est tronquee ou
rejete et ne peut pas ecrire hors du buffer alloue.

## Etape 5 - Transformer MQTT/Wi-Fi en reconnexion non bloquante

### Objectif

Eviter qu'une coupure reseau bloque le traitement RF ou les commandes locales.

### Travaux

- Inventorier les boucles `while` et les `delay()` presentes dans la connexion.
- Introduire des etats pour : hors ligne, Wi-Fi en cours, MQTT en cours,
  connecte et attente de reprise.
- Appliquer un backoff limite entre les tentatives.
- Utiliser un minuteur monotone base sur `millis()` avec gestion du
  debordement.
- Conserver les topics, la retention et le Last Will existants.
- Ne pas modifier les positions radio ni les sorties RFLink pendant la migration.

### Livrables

- Machine a etats Wi-Fi/MQTT.
- Tests manuels du reseau indisponible, reintegre puis deconnecte.
- Documentation des delais de reprise.

### Critere de fin

La boucle principale continue de recevoir des signaux pendant une perte de
reseau ou une indisponibilite du broker.

## Etape 6 - Simplifier l'integration des plugins

### Objectif

Reduire les modifications dispersées nécessaires pour ajouter un protocole.

### Travaux

- Inventorier les emplacements ou le numero d'un plugin doit etre repete.
- Generer, si possible, les inclusions et les enregistrements depuis un fichier
  d'index unique.
- Conserver un mecanisme compatible avec PlatformIO sans ajouter de generation
  au moment du lancement sur la carte.
- Verifier separément les limites de `PLUGIN_MAX` et `PLUGIN_TX_MAX`.
- Ajouter une validation precompilation detectant les numeros ou doublons.
- Conserver les configurations `general` et `uno` distinctes.

### Livrables

- Structure d'enregistrement simplifiee.
- Script ou mecanisme compatible avec la configuration actuelle.
- Guide court d'ajout d'un plugin.

### Critere de fin

L'ajout d'un plugin pilote necessite une modification d'indexation minimale et
compile sur les variantes concernées.

## Etape 7 - Nettoyer les formats historiques et les captures `Pulses`

### Objectif

Rendre le format de debug plus lisible sans modifier son interprétation RFLink.

### Travaux

- Inventorier les consommateurs de `Pulses=` et `Pulses(uSec)=`.
- Declarer un format simple pour ces sorties, si possible avec des colonnes ou
  une lecture CSV.
- Fournir une option compacte pour les espions de signal.
- Conserver temporairement le format historique sous un mode explicite.
- Documenter les longueurs, resolutions et valeurs du signal.
- Comparer les sorties avant/apres sur les vecteurs existants.

### Livrables

- Contrat de format de debug.
- Option de compatibilite historique.
- Vecteurs attendus pour les sorties debug.

### Critere de fin

Les utilisateurs existants peuvent encore obtenir les anciens formats et les
nouveaux outils peuvent parser les sorties de facon deterministe.

## Etape 8 - Corriger les operations temporelles sensibles

### Objectif

Eviter les comportements limites autour de `millis()`, `micros()` et des
debordements des compteurs.

### Travaux

- Centraliser les comparaisons de delais dans des fonctions ou macros testables.
- Utiliser des differences relatives avec gestion des unsigned :
  `elapsed = (uint32_t)(now - start)`.
- Revoir les boucles de timeout dans `2_Signal.cpp`, `2_Signal.h`,
  `3_Serial.cpp` et `6_WiFi_MQTT.cpp`.
- Faire des tests proches de `UINT32_MAX` sur cible ou en simulation.
- Eviter de comparer directement `millis()` a une valeur absolue apres une duree.

### Livrables

- Aides temporaires communes.
- Tests des delais normaux et proche du debordement.
- Procedure de validation longue duree.

### Critere de fin

Les delais conservent leur duree a travers un debordement du compteur et aucun
timeout ne reste en effet permanent ou négatif.

## Etape 9 - Deplacer les gros exemples hors des fichiers source

### Objectif

Reduire la taille des fichiers de plugins et rendre les exemples consultables
sans polluer le code compile.

### Travaux

- Identifier les captures importantes dans les commentaires historiques.
- Classer les captures par plugin ou protocole.
- Les exporter vers `test/fixtures` ou `docs/captures`.
- Conserver uniquement les commentaires techniques necessaires au developpement.
- Verifier que les exemples ne contiennent aucune machine-specific ou secret.
- Mettre a jour les liens depuis le plugin vers les fixtures concernées.

### Livrables

- Fichiers de captures entretenus.
- Source des plugins plus courte.
- Index des exemples disponibles.

### Critère de fin

Un developpement peut trouver les exemples par protocole sans parcourir des
centaines de lignes de commentaires dans un fichier `.c`.
