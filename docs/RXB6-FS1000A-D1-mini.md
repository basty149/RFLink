# Câblage RXB6 et FS1000A sur Wemos D1 mini

Ce câblage correspond aux broches configurées par RFLink pour une Wemos/LOLIN
D1 mini ESP8266. Il permet d'utiliser le RXB6 en réception et le FS1000A en
émission, en complément du CC1101.

## Connexions

| Module | Broche du module | Wemos D1 mini |
| --- | --- | --- |
| RXB6 | `VCC` | `3V3` |
| RXB6 | `GND` | `GND` |
| RXB6 | `DATA` | `D0` / GPIO16 |
| FS1000A | `VCC` | `5V` |
| FS1000A | `GND` | `GND` |
| FS1000A | `DATA` | `D2` / GPIO4 |

Les noms et l'ordre des broches peuvent varier selon le fabricant du module :
suivre les marquages `VCC`, `GND` et `DATA`, pas leur position physique.

## Alimentation et précautions

- Alimenter le RXB6 en 3,3 V. Ne pas alimenter ce montage en 5 V : sa sortie
  `DATA` est reliée directement à une entrée de l'ESP8266, qui n'est pas
  tolérante au 5 V.
- Alimenter le FS1000A depuis la broche 5 V de la carte, et non depuis une
  sortie GPIO. `DATA` est une entrée du FS1000A pilotée en 3,3 V par l'ESP8266.
- Relier ensemble les masses de la D1 mini, du RXB6, du FS1000A et du CC1101.
- Les broches D1, D5, D6, D7 et D8 sont utilisées par le CC1101 dans cette
  configuration. D0 et D2 sont affectées respectivement au RXB6 et au FS1000A.
  Pour le détail du CC1101, voir [EverBlu-CC1101.md](./EverBlu-CC1101.md).

Si une antenne filaire est utilisée, un fil d'environ 17,3 cm convient comme
point de départ pour le 433 MHz. Le raccorder au point `ANT` du module s'il
existe, et non à une broche GPIO.
