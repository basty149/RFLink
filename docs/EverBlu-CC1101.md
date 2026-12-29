# Integration du CC1101 et du protocole EverBlu

Cette page consigne l'integration du CC1101 et la prise en charge d'un compteur
d'eau EverBlu dans RFLink, pour les montages Arduino UNO, Mega et Wemos/LOLIN
D1 mini ESP8266 décrits ci-dessous.

## Matériel et câblage

| CC1101 | Fonction | Arduino UNO | Arduino Mega 2560 | Wemos/LOLIN D1 mini ESP8266 | Adaptation de niveau |
| --- | --- | --- | --- | --- | --- |
| Pin 1 | GND | GND | GND | GND | Direct |
| Pin 2 | VCC | 3.3 V | 3.3 V | 3.3 V | Direct |
| Pin 3 | GDO0 | D3 | D3 | D1 / GPIO5 | Direct (sortie 3.3 V du CC1101) |
| Pin 4 | CSN | D9 | D9 | D8 / GPIO15 | UNO/Mega : pont 1 kΩ / 2 kΩ; D1 mini : direct |
| Pin 5 | SCK | D13 | D52 | D5 / GPIO14 | UNO/Mega : pont 1 kΩ / 2 kΩ; D1 mini : direct |
| Pin 6 | MOSI | D11 | D51 | D7 / GPIO13 | UNO/Mega : pont 1 kΩ / 2 kΩ; D1 mini : direct |
| Pin 7 | MISO | D12 | D50 | D6 / GPIO12 | Direct |
| Pin 8 | GDO2 | Non connecté | Non connecté | Non connecté | Laisser libre |

Le SPI matériel de l'UNO utilise D11, D12 et D13; celui du Mega 2560 utilise
D51 (MOSI), D50 (MISO) et D52 (SCK). La broche SS matérielle doit rester en
sortie pour conserver le mode maître : D10 sur l'UNO et D53 sur le Mega. Elle
n'est pas le CSN du CC1101, raccordé à D9 sur les deux cartes. Les affectations
CC1101 sont centralisées dans `RFLink/1_Radio.h`; le pilote les utilise et
`SPI.begin()` initialise les broches SPI matérielles.

Le CC1101 est alimenté en 3.3 V. Pour chaque pont, placer la résistance de 1 kΩ
en série entre la broche 5 V de l'Arduino et l'entrée CC1101, puis la résistance
de 2 kΩ entre cette entrée et GND. Cela abaisse environ 5 V à 3.3 V. Les ponts
ne sont requis que sur CSN, SCK et MOSI, pas sur MISO ou GDO0.
Sur le D1 mini, le SPI matériel utilise D5/D6/D7 et les signaux 3.3 V sont
raccordés directement, sans pont diviseur. D8/GPIO15 (CSN) est une broche de
démarrage et doit rester LOW pendant le reset; ne pas ajouter de pull-up sur
CSN. Après le démarrage, le firmware configure CSN en sortie et le maintient
HIGH au repos.

Pour utiliser aussi le RXB6 et le FS1000A sur ce D1 mini, RFLink affecte RXB6
DATA à D0/GPIO16 et FS1000A DATA à D2/GPIO4. Ces deux modules doivent être
alimentés directement, car les sorties de commande d'alimentation sont
désactivées afin de libérer D5/D7 pour le SPI. Relier toutes les masses.

## Fichiers et responsabilités

- `RFLink/EverBlu/cc1101.cpp` initialise le CC1101, configure ses registres,
  échange les données sur SPI, émet la requête de lecture EverBlu, reçoit et
  décode le rapport du compteur, et lit/écrit l'index de fréquence EEPROM.
- `RFLink/EverBlu/cc1101.h` expose les fonctions du pilote et la structure
  `tmeter_data`. Les litres utilisent `uint32_t`, car `int` et `unsigned int`
  ne peuvent pas représenter 1 418 011 sur l'UNO.
- `RFLink/EverBlu/everblu_meters.h` regroupe les paramètres du compteur, de la
  plage de fréquences et de l'EEPROM.
- `RFLink/EverBlu/utils.cpp` et `utils.h` fournissent le CRC Kermit, la
  construction et l'encodage de la requête, ainsi que le décodage du flux reçu.
- `RFLink/Plugins/Plugin_085.c` implémente le plugin TX EverBlu. Il est inclus
  et enregistré par `RFLink/5_Plugin.cpp` sous `PLUGIN_TX_085`, et utilise le
  chemin TX (pas le plugin RX `PLUGIN_085`).
- `RFLink/3_Serial.cpp` distribue les commandes série aux plugins TX et gère
  les réponses personnalisées produites dans `pbuffer`.
- `RFLink/4_Display.cpp` et `RFLink/4_Display.h` conservent
  `display_METER(unsigned int)` pour les usages existants. Le plugin EverBlu
  assemble le champ `METER` comme une chaîne dans `pbuffer`, afin de préserver
  les litres 32 bits sans changer cette API partagée.
- `RFLink/Plugins/_Plugin_Config_01.h` contient l'activation TX générale.
  Le profil `RFLink/Plugins/_Plugin_Config_01_uno.h` n'active pas
  `PLUGIN_TX_085`; le plugin n'est donc pas inclus dans le firmware UNO par
  défaut.

## Commandes prises en charge

Le plugin attend six champs terminés par un point-virgule :

```text
10;<séquence>;EverBlu;<ID>;<SWITCH>;<CMD>;
```

Par exemple : `10;01;EverBlu;000001;1;ON;`. Le plugin accepte un ID
hexadécimal de six caractères et les valeurs `SWITCH=1` ou `SWITCH=2`.

### Test du CC1101

```text
10;01;EverBlu;000001;1;ON;
```

Le CC1101 est initialisé sur la fréquence mémorisée si elle est valide, sinon
sur la fréquence par défaut. La vérification contrôle `PARTNUM` et `VERSION`.
La réponse est similaire à :

```text
20;<séquence RFLink>;EverBlu;ID=000001;SWITCH=1;CMD=ON;
```

`CMD=OFF` indique un échec d'initialisation ou d'identification du module.

### Recherche de fréquence

```text
10;01;EverBlu;000001;1;PAIR;
```

Le plugin balaie de 433.7600 MHz par pas de 0.0005 MHz, sur 260 positions
(jusqu'à 433.8895 MHz). À la première réponse de compteur jugée valide, il
enregistre l'index de fréquence en EEPROM puis répond `20;<séquence>;OK;`.
Si le test échoue, il renvoie `CMD=OFF` dans une réponse EverBlu.
À chaque fréquence, le pilote envoie la séquence de réveil et la requête.
Chaque réponse (acquittement puis rapport compteur) est reçue en deux phases :
détection du premier synchronisme `55 50` à 2,4 kbit/s, puis reconfiguration
sur `FF F0` à 9,59 kbit/s pour capturer les données.
Les traces de progression sont activées par `EVERBLU_PAIR_DEBUG` dans
`RFLink/Plugins/Plugin_085.c`. Elles apparaissent dans la console série sous
le préfixe `[EverBlu PAIR]`, tous les dix essais. Pour les désactiver,
commenter cette définition puis recompiler. Elles partagent l'UART avec les
messages RFLink et peuvent perturber un logiciel qui interprète les lignes
série.

### Lecture du compteur

```text
10;01;EverBlu;000001;2;ON;
```

La lecture utilise la fréquence enregistrée. En cas de succès, la réponse a la
forme :

```text
20;<séquence RFLink>;EverBlu;ID=000001;SWITCH=2;METER=1418011;BAT=OK;
```

Le champ ID est l'ID RFLink fourni par Domoticz; le compteur interne de lecture
EverBlu n'est pas transmis. `BAT=OK` signifie que l'autonomie est strictement
supérieure à six mois; sinon la valeur est `BAT=LOW`. Une lecture invalide
renvoie `CMD=OFF`, pas une trame de mesure de succès.

La lecture n'est pas planifiée automatiquement. Il appartient à Domoticz ou à
un système externe d'envoyer la commande de lecture au rythme voulu.

## Stockage de la fréquence

La fréquence est stockée comme un index 16 bits aux adresses EEPROM 0 et 1.
Les 260 valeurs valides sont reconstruites à partir de la fréquence initiale
et du pas; les valeurs non valides et les index hors plage sont rejetés.
L'UNO et le Mega utilisent leur EEPROM matérielle. L'ESP32 et l'ESP8266
initialisent l'émulation EEPROM sur flash avant lecture/écriture et valident
l'écriture avec `commit()`. Avant d'utiliser ces deux adresses, vérifier
qu'aucune autre fonctionnalité du montage ne les réserve.

## Validation et limites connues

- Les diagnostics de l'éditeur n'ont pas signalé d'erreur sur les sources
  modifiées lors des dernières vérifications.
- Le chemin série ajoute la réponse générique RFLink `OK` après l'exécution
  reconnue d'un plugin TX. Les réponses protocole produites par EverBlu dans
  `pbuffer` peuvent donc être suivies de cet acquittement générique.
- Les compilations PlatformIO UNO, Mega, ESP32 et D1 mini ont été vérifiées.
- Les traces de pairing et les messages RFLink partagent l'UART; `stderr` ne
  constitue pas un canal distinct sur ces cartes Arduino sans redirection
  explicite vers une autre interface.
- Les échanges RF, les niveaux électriques et la détection de fréquence
  doivent donc encore être validés sur le montage physique.
- Il faut activer `PLUGIN_TX_085` dans `_Plugin_Config_01_uno.h` pour inclure
  EverBlu dans le firmware UNO.
