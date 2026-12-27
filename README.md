# Voyager-clock

Horloge pour la maquette Voyager avec un ESP32-C3, un écran OLED SSD1306 64 × 32 et un module DS3231. Le Wi-Fi et la synchronisation NTP ne sont plus utilisés.

Le DS3231 conserve l'heure grâce à sa pile. La mémoire AT24C32 présente sur certaines cartes n'est pas utilisée.

## Bibliothèques Arduino

Installez depuis le gestionnaire de bibliothèques :

- Adafruit RTClib
- Adafruit GFX Library
- Adafruit SSD1306

## Câblage

| Composant | Connexion |
| --- | --- |
| DS3231 VCC | 3V3, si le module est compatible avec cette tension |
| DS3231 GND | GND |
| DS3231 SDA | GPIO21 |
| DS3231 SCL | GPIO20 |
| OLED VCC | 3V3 |
| OLED GND | GND |
| OLED SDA | GPIO21 |
| OLED SCL | GPIO20 |

Installez la pile du DS3231, généralement CR1220 ou CR2032 selon le module. Vérifiez la fiche technique du module et ne soumettez pas les lignes I²C à une tension de 5 V.

Les LED restent connectées aux GPIO2 (verte), GPIO3 (jaune) et GPIO8 (rouge), avec leurs résistances.

## Utilisation

1. Ouvrez `voyager_clock/voyager_clock.ino` dans l'IDE Arduino.
2. Sélectionnez la carte ESP32-C3 et téléversez le sketch.
3. Ouvrez le moniteur série à **115200 bauds** avec le retour à la ligne activé.
4. Réglez une première fois la date et l'heure avec la commande `SET` :

```text
SET 2025 06 18 21 45 00
```

Cet exemple correspond au 18 juin 2025 à 21:45:00.

Autres commandes :

```text
GET
HELP
```

L'écran affiche les heures en haut, les minutes en bas et les secondes en petit. Après le réglage initial, le DS3231 conserve l'heure même si la maquette est éteinte. Il peut néanmoins se décaler légèrement avec le temps et la température.
