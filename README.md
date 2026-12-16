# Détecteur de bruit connecté

Prototype ESP32 qui surveille un niveau sonore relatif, signale les dépassements avec une LED et prépare les mesures pour une publication MQTT.

**[Lancer la démo interactive dans Wokwi](https://wokwi.com/projects/483427224655915009)**

> La démo utilise une séquence de niveaux simulés et un potentiomètre. Elle ne reçoit pas de son réel et ne mesure pas des décibels acoustiques dBA.

## Fonctionnement

Au démarrage, le système calcule une référence à partir de dix valeurs RMS simulées. Il compare ensuite chaque niveau à cette référence. La machine à états applique une hystérésis pour éviter que la LED ne clignote autour du seuil :

- La LED rouge s’allume après **5 secondes consécutives à +12 dB ou plus**.
- Elle s’éteint après **3 secondes consécutives à +8 dB ou moins**.
- Une valeur située entre ces seuils remet le compteur en cours à zéro.

En mode démo, le scénario se répète toutes les 14 secondes. L’alerte s’allume à la seconde 8 et s’éteint à la seconde 13. Déplacez l’interrupteur vers **MANUEL** pour régler le niveau avec le potentiomètre.

Le niveau affiché correspond à la formule **ΔdB = 20 log₁₀(RMS / R₀)**. Il est relatif à la référence simulée, pas à une mesure calibrée en dBA.

## Matériel et broches simulés

| Élément | Connexion ESP32 |
| --- | --- |
| LED rouge | GPIO 27, résistance 330 Ω en série |
| Potentiomètre, signal | GPIO 34 |
| Interrupteur de mode | GPIO 32, rappel interne au niveau haut |
| OLED SSD1306, SDA | GPIO 21 |
| OLED SSD1306, SCL | GPIO 22 |
| OLED SSD1306 | I²C, adresse 0x3C, alimentation 3,3 V |

Dans le montage physique envisagé, un microphone I²S SPH0645 fournit l’audio. Le sketch Wokwi remplace sa lecture par des données simulées. La démo ne teste pas le microphone.

## Lancer la simulation

Ouvrez le lien Wokwi ci-dessus et cliquez sur **▶**. Le moniteur série est réglé à **115200 bauds**. Les dix premières secondes affichent la calibration, puis les mesures et les messages MQTT simulés.

Pour compiler le projet localement :

1. Installez [PlatformIO pour VS Code](https://platformio.org/install/ide?install=vscode).
2. Clonez ce dépôt et ouvrez son dossier dans VS Code.
3. Lancez `pio run` depuis le terminal PlatformIO.
4. Ouvrez `diagram.json` dans l’extension Wokwi, puis démarrez le simulateur.

Les bibliothèques nécessaires sont listées dans `platformio.ini` et `libraries.txt`.

## Messages MQTT

Par défaut, MQTT est **désactivé**. La démo affiche les messages attendus dans le moniteur série, sans contacter de courtier externe.

- `salle01/bruit` : mesure périodique en QoS 0.
- `salle01/alerte` : changements d’état en QoS 1.

Pour une installation personnelle, activez MQTT dans le sketch et fournissez les paramètres du courtier via un fichier local `config_privee.h`. Gardez ce fichier, les certificats privés et les identifiants hors du dépôt. Le fichier `.gitignore` exclut déjà les chemins de secrets usuels et les artefacts de compilation.

## Fichiers

- `sketch.ino` : programme ESP32 et logique d’alerte.
- `diagram.json` : composants Wokwi et câblage.
- `platformio.ini` : cible et dépendances PlatformIO.
- `libraries.txt` : bibliothèques pour Wokwi.
