# ESP32 DHT22 MQTT Monitor

Simulation IoT réalisée sur **Wokwi** avec un **ESP32** permettant de surveiller la température et l'humidité via un capteur **DHT22**, de gérer des alertes visuelles par LED et de publier les mesures au format JSON sur un broker **MQTT**.

## Matériel et câblage

| Composant | Broche ESP32 | Rôle |
| :--- | :--- | :--- |
| **Capteur DHT22** | `GPIO 4` | Lecture de la température (°C) et de l'humidité (%) |
| **LED Verte** | `GPIO 18` | Température normale (`20 °C ≤ T ≤ 30 °C`) |
| **LED Rouge** | `GPIO 2` | Alerte (`T > 30 °C` ou Mode Test actif) |
| **Bouton-poussoir** | `GPIO 25` (`INPUT_PULLUP`) | Bascule entre Mode Normal et Mode Test (anti-rebond 50 ms) |

## Configuration MQTT

* **Broker :** `broker.hivemq.com` (port `1883`)
* **Topic :** `iotmonitor/monprojet/temperature`
* **Fréquence d'envoi :** toutes les 2 secondes
* **Exemple de payload JSON :**
  ```json
  {
    "deviceId": "esp32-labo-01",
    "temperature": 24.5,
    "unit": "C",
    "alert": false
  }
